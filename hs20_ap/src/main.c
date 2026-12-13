/*
 * 802.11u / Hotspot 2.0 lab access point for the ESP32-WROOM-32E.
 *
 * Beacons carry an Interworking element (chargeable public, internet bit
 * set), an Advertisement Protocol element (ANQP), a Roaming Consortium
 * element, and a Hotspot 2.0 Release 2 indication. The consortium element
 * names three dummy carriers; a fourth is only in the ANQP reply. That reply
 * also names PLMN 310-260, the realm wlan.mnc260.mcc310.3gppnetwork.org, and
 * the domain t-mobile.com, which is what a T-Mobile phone matches. The beacon
 * is advertised as WPA2-Enterprise so the phone runs Passpoint discovery and
 * sends GAS. Public Action GAS requests are answered from the AP. A phone
 * that answers the beacon prints a console banner and blinks the status LED.
 * There is no 802.1X authenticator, so the phone will not finish joining, and
 * there is no upstream internet.
 */

#include <string.h>

#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4_server.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/wifi_mgmt.h>

#include <esp_mac.h>
#include <esp_wifi.h>

LOG_MODULE_REGISTER(hs20_ap, LOG_LEVEL_INF);

#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"

#define SSID "Zephyr-HS20"
#define AP_IP "192.168.4.1"
#define AP_MASK "255.255.255.0"

/* esp_wifi_driver.h: WIFI_APPIE_RAM_BEACON / PROBE_RSP. The blob copies these
 * bytes onto the end of the beacon and probe response.
 */
#define APPIE_BEACON 11
#define APPIE_PROBE_RSP 12

#define WLAN_EID_RSN 48
#define WLAN_EID_INTERWORKING 107
#define WLAN_EID_ADV_PROTO 108
#define WLAN_EID_ROAMING_CONSORTIUM 111
#define WLAN_EID_VENDOR 221

#define ANQP_QUERY_LIST 256
#define ANQP_CAPABILITY_LIST 257
#define ANQP_VENUE_NAME 258
#define ANQP_NETWORK_AUTH_TYPE 260
#define ANQP_ROAMING_CONSORTIUM 261
#define ANQP_IP_ADDR_TYPE 262
#define ANQP_NAI_REALM 263
#define ANQP_3GPP_CELLULAR_NETWORK 264
#define ANQP_DOMAIN_NAME 268
#define ANQP_VENDOR_SPECIFIC 56797

#define GAS_INITIAL_REQUEST 10
#define GAS_INITIAL_RESPONSE 11
#define GAS_COMEBACK_REQUEST 12
#define GAS_COMEBACK_RESPONSE 13
#define GAS_STATUS_NONE 60

#define HS20_ANQP_TYPE 0x11
#define HS20_QUERY_LIST 1
#define HS20_CAPABILITY_LIST 2
#define HS20_OPERATOR_NAME 3
#define HS20_WAN_METRICS 4
#define HS20_CONN_CAPABILITY 5

extern int esp_wifi_set_appie_internal(uint8_t type, uint8_t *ie, uint16_t len, uint8_t flag);

/* Chargeable public (2) with the internet bit set, venue group 2 type 8.
 * A test network with the internet bit clear is skipped by phone Passpoint
 * discovery. The consortium element holds the first three dummy OIs. One more
 * OI is only in the ANQP list, so the Number of ANQP OIs field is 1. OI #1
 * and OI #2 are 3 octets (0x33); OI #3's length is whatever remains. The
 * Advertisement Protocol element stays at offset 5; GAS responses copy it.
 */
static const uint8_t hs20_ies[] = {
	WLAN_EID_INTERWORKING, 3, 0x12, 2, 8,
	WLAN_EID_ADV_PROTO, 2, 0x7f, 0x00,
	WLAN_EID_ROAMING_CONSORTIUM, 11, 1, 0x33, 0xaa, 0xaa, 0x01, 0xaa, 0xaa, 0x02, 0xaa, 0xaa,
	0x03,
	/* Release 2, downstream group frames disabled, ANQP domain id 0. */
	WLAN_EID_VENDOR, 7, 0x50, 0x6f, 0x9a, 0x10, 0x15, 0x00, 0x00,
};

/* WPA2-Enterprise, CCMP, PMF required. Appended only when the stack will not
 * advertise enterprise mode itself. Without an RSN element the phone treats
 * the BSS as open and does not send GAS.
 */
static const uint8_t rsn_ie[] = {
	WLAN_EID_RSN, 20, 0x01, 0x00, 0x00, 0x0f, 0xac, 0x04, 0x01, 0x00, 0x00, 0x0f, 0xac, 0x04, 0x01,
	0x00, 0x00, 0x0f, 0xac, 0x01, 0xc0, 0x00,
};

static const uint8_t anqp_cap[] = {
	0x01, 0x01, 0x02, 0x01, 0x04, 0x01, 0x05, 0x01, 0x06, 0x01, 0x07, 0x01, 0x08, 0x01,
	0x0c, 0x01, 0xdd, 0xdd,
};
/* Venue group 2 / type 8, then one name duple: eng, "Zephyr lab". */
static const uint8_t anqp_venue[] = {
	2, 8, 13, 'e', 'n', 'g', 'Z', 'e', 'p', 'h', 'y', 'r', ' ', 'l', 'a', 'b',
};
static const uint8_t anqp_auth[] = {0x00, 0x00, 0x00};
static const uint8_t anqp_ip[] = {0x03};
/* All four dummy OIs, including the three already in the beacon. */
static const uint8_t anqp_roaming[] = {
	3, 0xaa, 0xaa, 0x01,
	3, 0xaa, 0xaa, 0x02,
	3, 0xaa, 0xaa, 0x03,
	3, 0xaa, 0xaa, 0x04,
};
/* "MCC-MNC". MCC is 3 digits. MNC is 2 or 3. These four are the ITU test range. */
static const char *const plmn_ids[] = {
	"001-01",
	"001-02",
	"001-03",
	"001-04",
	"310-260"
};

static uint8_t anqp_3gpp[5 + 3 * ARRAY_SIZE(plmn_ids)];
static uint16_t anqp_3gpp_len;
/* Realm count, then each realm. zephyr.local is this lab. The .example realms
 * are the dummy carriers and list no EAP methods. The 3GPP realm is the one a
 * T-Mobile SIM matches: encoding 0, EAP-AKA, credential type USIM.
 */
static const uint8_t anqp_realm[] = {
	0x06, 0x00,
	0x0f, 0x00, 0x00, 0x0c, 'z', 'e', 'p', 'h', 'y', 'r', '.', 'l', 'o', 'c', 'a', 'l', 0x00,
	0x10, 0x00, 0x00, 0x0d, 'a', 'l', 'p', 'h', 'a', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e', 0x00,
	0x10, 0x00, 0x00, 0x0d, 'b', 'r', 'a', 'v', 'o', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e', 0x00,
	0x12, 0x00, 0x00, 0x0f, 'c', 'h', 'a', 'r', 'l', 'i', 'e', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e',
	0x00,
	0x10, 0x00, 0x00, 0x0d, 'd', 'e', 'l', 't', 'a', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e', 0x00,
	0x2b, 0x00, 0x00, 34, 'w', 'l', 'a', 'n', '.', 'm', 'n', 'c', '2', '6', '0', '.', 'm', 'c', 'c',
	'3', '1', '0', '.', '3', 'g', 'p', 'p', 'n', 'e', 't', 'w', 'o', 'r', 'k', '.', 'o', 'r', 'g',
	0x01, 0x06, 23, 0x01, 0x05, 0x01, 0x02,
};
static const uint8_t anqp_domain[] = {
	0x0c, 'z', 'e', 'p', 'h', 'y', 'r', '.', 'l', 'o', 'c', 'a', 'l',
	0x0d, 'a', 'l', 'p', 'h', 'a', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e',
	0x0d, 'b', 'r', 'a', 'v', 'o', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e',
	0x0f, 'c', 'h', 'a', 'r', 'l', 'i', 'e', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e',
	0x0d, 'd', 'e', 'l', 't', 'a', '.', 'e', 'x', 'a', 'm', 'p', 'l', 'e',
	0x0c, 't', '-', 'm', 'o', 'b', 'i', 'l', 'e', '.', 'c', 'o', 'm',
	34, 'w', 'l', 'a', 'n', '.', 'm', 'n', 'c', '2', '6', '0', '.', 'm', 'c', 'c', '3', '1', '0',
	'.', '3', 'g', 'p', 'p', 'n', 'e', 't', 'w', 'o', 'r', 'k', '.', 'o', 'r', 'g',
};

static const uint8_t hs_cap[] = {HS20_CAPABILITY_LIST, HS20_OPERATOR_NAME, HS20_WAN_METRICS,
				 HS20_CONN_CAPABILITY};
/* Length covers the language code and the name. WAN link status is up. */
static const uint8_t hs_name[] = {
	10, 'e', 'n', 'g', 'Z', 'e', 'p', 'h', 'y', 'r',
};
static const uint8_t hs_wan[13] = {0x01};
static const uint8_t hs_conn[] = {
	6, 0, 80, 0, 6, 1, 187, 0,
};

static uint8_t bssid[6];

struct gas_job {
	struct k_spinlock lock;
	bool pending;
	uint8_t sta[6];
	uint8_t dialog;
	uint8_t action;
	uint8_t query[384];
	uint16_t query_len;
};

static struct gas_job gas_job;
static struct k_work gas_work;

/* GPIO2 is the blue LED on common ESP32 DevKit boards. Official DevKitC
 * boards have no user LED; the banner still prints.
 */
#define STATUS_LED_NODE DT_ALIAS(led0)

#if DT_NODE_HAS_STATUS(STATUS_LED_NODE, okay)
static const struct gpio_dt_spec status_led = GPIO_DT_SPEC_GET(STATUS_LED_NODE, gpios);
static struct k_work_delayable blink_work;
static int blink_toggles;
static bool status_led_ready;

static void blink_work_fn(struct k_work *work)
{
	ARG_UNUSED(work);
	if (!status_led_ready || blink_toggles <= 0) {
		return;
	}
	/* Even counts are on, so a count of 6 flashes three times and ends off. */
	gpio_pin_set_dt(&status_led, (blink_toggles % 2) == 0);
	blink_toggles--;
	if (blink_toggles > 0) {
		k_work_schedule(&blink_work, K_MSEC(120));
	}
}

static void status_led_init(void)
{
	k_work_init_delayable(&blink_work, blink_work_fn);
	if (!gpio_is_ready_dt(&status_led)) {
		LOG_WRN("status LED not ready; phone alerts will print only");
		return;
	}
	if (gpio_pin_configure_dt(&status_led, GPIO_OUTPUT_INACTIVE) != 0) {
		LOG_WRN("status LED configure failed; phone alerts will print only");
		return;
	}
	status_led_ready = true;
}

static void status_led_blink(void)
{
	if (!status_led_ready) {
		return;
	}
	/* Three flashes. Cancel a blink already in progress so the LED ends off. */
	k_work_cancel_delayable(&blink_work);
	gpio_pin_set_dt(&status_led, 0);
	blink_toggles = 6;
	k_work_schedule(&blink_work, K_NO_WAIT);
}
#else
static void status_led_init(void)
{
}

static void status_led_blink(void)
{
}
#endif

static void note_phone_response(const uint8_t sta[6], uint8_t dialog)
{
	printk("\n*** phone responded to beacon: " MACSTR " dialog %u ***\n", sta[0], sta[1],
	       sta[2], sta[3], sta[4], sta[5], dialog);
	status_led_blink();
}

struct wbuf {
	uint8_t *p;
	size_t n;
	size_t cap;
};

static bool wput(struct wbuf *b, const void *data, size_t len)
{
	if (b->n + len > b->cap) {
		return false;
	}
	memcpy(b->p + b->n, data, len);
	b->n += len;
	return true;
}

/* Pack one "MCC-MNC" id into the 3 BCD octets of a PLMN information item.
 * A 2-digit MNC stores 0xf in the unused digit.
 */
static int plmn_id_to_octets(const char *id, uint8_t out[3])
{
	const char *dash;
	const char *mnc;
	size_t mcc_len;
	size_t mnc_len;
	size_t i;

	if (id == NULL) {
		return -EINVAL;
	}
	dash = strchr(id, '-');
	if (dash == NULL) {
		return -EINVAL;
	}
	mcc_len = (size_t)(dash - id);
	mnc = dash + 1;
	mnc_len = strlen(mnc);
	if (mcc_len != 3 || (mnc_len != 2 && mnc_len != 3)) {
		return -EINVAL;
	}
	for (i = 0; i < mcc_len; i++) {
		if (id[i] < '0' || id[i] > '9') {
			return -EINVAL;
		}
	}
	for (i = 0; i < mnc_len; i++) {
		if (mnc[i] < '0' || mnc[i] > '9') {
			return -EINVAL;
		}
	}

	out[0] = (uint8_t)(((id[1] - '0') << 4) | (id[0] - '0'));
	out[1] = (uint8_t)(((mnc_len == 2 ? 0xf : (mnc[2] - '0')) << 4) | (id[2] - '0'));
	out[2] = (uint8_t)(((mnc[1] - '0') << 4) | (mnc[0] - '0'));
	return 0;
}

/* Build the 3GPP Cellular Network ANQP payload: GUD, one PLMN List, then each id. */
static int plmn_ids_to_anqp(const char *const *ids, size_t count, uint8_t *out, size_t cap)
{
	size_t need;
	size_t i;

	if (ids == NULL || count == 0 || (1 + 3 * count) > 0x7f) {
		return -EINVAL;
	}
	need = 5 + 3 * count;
	if (out == NULL || need > cap) {
		return -EINVAL;
	}
	out[0] = 0;
	out[1] = (uint8_t)(3 + 3 * count);
	out[2] = 0;
	out[3] = (uint8_t)(1 + 3 * count);
	out[4] = (uint8_t)count;
	for (i = 0; i < count; i++) {
		if (plmn_id_to_octets(ids[i], out + 5 + 3 * i) != 0) {
			return -EINVAL;
		}
	}
	return (int)need;
}

static bool put_anqp(struct wbuf *b, uint16_t id, const uint8_t *payload, uint16_t len)
{
	uint8_t hdr[4] = {id & 0xff, id >> 8, len & 0xff, len >> 8};

	return wput(b, hdr, sizeof(hdr)) && (len == 0 || wput(b, payload, len));
}

static bool put_hs(struct wbuf *b, uint8_t subtype, const uint8_t *payload, uint16_t len)
{
	uint8_t body[8 + 16];
	uint16_t blen = 6 + len;

	if (len > 16) {
		return false;
	}
	body[0] = 0x50;
	body[1] = 0x6f;
	body[2] = 0x9a;
	body[3] = HS20_ANQP_TYPE;
	body[4] = subtype;
	body[5] = 0;
	memcpy(body + 6, payload, len);
	return put_anqp(b, ANQP_VENDOR_SPECIFIC, body, blen);
}

static bool wanted(const uint16_t *ids, int nids, uint16_t id)
{
	for (int i = 0; i < nids; i++) {
		if (ids[i] == id) {
			return true;
		}
	}
	return false;
}

static size_t build_anqp(const uint8_t *query, uint16_t qlen, uint8_t *out, size_t cap)
{
	uint16_t ids[12];
	uint8_t subtypes[6];
	int nids = 0;
	int nsub = 0;
	bool saw_list = false;
	bool saw_hs_query = false;
	struct wbuf b = {.p = out, .cap = cap};

	for (uint16_t off = 0; off + 4 <= qlen;) {
		uint16_t id = query[off] | (query[off + 1] << 8);
		uint16_t len = query[off + 2] | (query[off + 3] << 8);
		const uint8_t *payload = query + off + 4;

		if ((uint32_t)off + 4 + len > qlen) {
			break;
		}
		if (id == ANQP_QUERY_LIST) {
			saw_list = true;
			for (uint16_t i = 0; i + 1 < len && nids < (int)ARRAY_SIZE(ids); i += 2) {
				ids[nids++] = payload[i] | (payload[i + 1] << 8);
			}
		} else if (id == ANQP_VENDOR_SPECIFIC && len >= 6 && payload[0] == 0x50 &&
			   payload[1] == 0x6f && payload[2] == 0x9a && payload[3] == HS20_ANQP_TYPE &&
			   payload[4] == HS20_QUERY_LIST) {
			saw_hs_query = true;
			for (uint16_t i = 6; i < len && nsub < (int)ARRAY_SIZE(subtypes); i++) {
				subtypes[nsub++] = payload[i];
			}
		} else if (!saw_list && nids < (int)ARRAY_SIZE(ids)) {
			ids[nids++] = id;
		}
		off = off + 4 + len;
	}

	if (!saw_list && nids == 0) {
		ids[nids++] = ANQP_CAPABILITY_LIST;
	}
	if ((saw_list && wanted(ids, nids, ANQP_VENDOR_SPECIFIC) && !saw_hs_query) ||
	    (!saw_list && !saw_hs_query && wanted(ids, nids, ANQP_VENDOR_SPECIFIC))) {
		subtypes[nsub++] = HS20_CAPABILITY_LIST;
	}

	if (wanted(ids, nids, ANQP_CAPABILITY_LIST)) {
		put_anqp(&b, ANQP_CAPABILITY_LIST, anqp_cap, sizeof(anqp_cap));
	}
	if (wanted(ids, nids, ANQP_VENUE_NAME)) {
		put_anqp(&b, ANQP_VENUE_NAME, anqp_venue, sizeof(anqp_venue));
	}
	if (wanted(ids, nids, ANQP_NETWORK_AUTH_TYPE)) {
		put_anqp(&b, ANQP_NETWORK_AUTH_TYPE, anqp_auth, sizeof(anqp_auth));
	}
	if (wanted(ids, nids, ANQP_ROAMING_CONSORTIUM)) {
		put_anqp(&b, ANQP_ROAMING_CONSORTIUM, anqp_roaming, sizeof(anqp_roaming));
	}
	if (wanted(ids, nids, ANQP_IP_ADDR_TYPE)) {
		put_anqp(&b, ANQP_IP_ADDR_TYPE, anqp_ip, sizeof(anqp_ip));
	}
	if (wanted(ids, nids, ANQP_NAI_REALM)) {
		put_anqp(&b, ANQP_NAI_REALM, anqp_realm, sizeof(anqp_realm));
	}
	if (anqp_3gpp_len > 0 && wanted(ids, nids, ANQP_3GPP_CELLULAR_NETWORK)) {
		put_anqp(&b, ANQP_3GPP_CELLULAR_NETWORK, anqp_3gpp, anqp_3gpp_len);
	}
	if (wanted(ids, nids, ANQP_DOMAIN_NAME)) {
		put_anqp(&b, ANQP_DOMAIN_NAME, anqp_domain, sizeof(anqp_domain));
	}
	for (int i = 0; i < nsub; i++) {
		switch (subtypes[i]) {
		case HS20_CAPABILITY_LIST:
			put_hs(&b, HS20_CAPABILITY_LIST, hs_cap, sizeof(hs_cap));
			break;
		case HS20_OPERATOR_NAME:
			put_hs(&b, HS20_OPERATOR_NAME, hs_name, sizeof(hs_name));
			break;
		case HS20_WAN_METRICS:
			put_hs(&b, HS20_WAN_METRICS, hs_wan, sizeof(hs_wan));
			break;
		case HS20_CONN_CAPABILITY:
			put_hs(&b, HS20_CONN_CAPABILITY, hs_conn, sizeof(hs_conn));
			break;
		default:
			break;
		}
	}
	return b.n;
}

static void send_gas(const uint8_t sta[6], uint8_t dialog, uint8_t action, const uint8_t *query,
		     uint16_t query_len)
{
	uint8_t frame[800];
	uint8_t anqp[640];
	size_t anqp_len = 0;
	size_t n = 0;
	uint8_t response_action = GAS_INITIAL_RESPONSE;
	uint16_t status = 0;

	if (action == GAS_COMEBACK_REQUEST) {
		response_action = GAS_COMEBACK_RESPONSE;
		status = GAS_STATUS_NONE;
	} else {
		anqp_len = build_anqp(query, query_len, anqp, sizeof(anqp));
	}

	memset(frame, 0, 24);
	frame[0] = 0xd0;
	memcpy(frame + 4, sta, 6);
	memcpy(frame + 10, bssid, 6);
	memcpy(frame + 16, bssid, 6);
	n = 24;
	frame[n++] = 4;
	frame[n++] = response_action;
	frame[n++] = dialog;
	frame[n++] = status & 0xff;
	frame[n++] = status >> 8;
	if (response_action == GAS_COMEBACK_RESPONSE) {
		frame[n++] = 0;
	}
	frame[n++] = 0;
	frame[n++] = 0;
	memcpy(frame + n, hs20_ies + 5, 4);
	n += 4;
	frame[n++] = anqp_len & 0xff;
	frame[n++] = anqp_len >> 8;
	if (anqp_len > 0) {
		memcpy(frame + n, anqp, anqp_len);
		n += anqp_len;
	}

	esp_err_t err = esp_wifi_80211_tx(WIFI_IF_AP, frame, n, true);

	if (err != ESP_OK) {
		LOG_ERR("GAS response failed (%d)", err);
		return;
	}
	LOG_INF("GAS dialog %u answered for " MACSTR ", %u ANQP bytes", dialog, sta[0], sta[1],
		sta[2], sta[3], sta[4], sta[5], (unsigned int)anqp_len);
}

static void gas_work_fn(struct k_work *work)
{
	uint8_t sta[6];
	uint8_t query[sizeof(gas_job.query)];
	uint16_t query_len;
	uint8_t dialog;
	uint8_t action;

	ARG_UNUSED(work);
	k_spinlock_key_t key = k_spin_lock(&gas_job.lock);

	if (!gas_job.pending) {
		k_spin_unlock(&gas_job.lock, key);
		return;
	}
	memcpy(sta, gas_job.sta, 6);
	dialog = gas_job.dialog;
	action = gas_job.action;
	query_len = gas_job.query_len;
	memcpy(query, gas_job.query, query_len);
	gas_job.pending = false;
	k_spin_unlock(&gas_job.lock, key);

	send_gas(sta, dialog, action, query, query_len);
	/* Initial request is the phone answering the beacon. Comeback frames
	 * are the same dialog, so they stay on the ordinary answer log.
	 */
	if (action == GAS_INITIAL_REQUEST) {
		note_phone_response(sta, dialog);
	}
}

static void promiscuous_cb(void *buf, wifi_promiscuous_pkt_type_t type)
{
	const wifi_promiscuous_pkt_t *pkt = buf;
	const uint8_t *frame;
	unsigned int len;
	unsigned int body;
	unsigned int adv_len;
	uint16_t query_len;

	if (type != WIFI_PKT_MGMT || pkt == NULL) {
		return;
	}
	if (pkt->rx_ctrl.sig_len < 24 + 4) {
		return;
	}
	len = pkt->rx_ctrl.sig_len - 4;
	frame = pkt->payload;
	if (frame[0] != 0xd0 || memcmp(frame + 4, bssid, 6) != 0) {
		return;
	}
	if (len < 24 + 7 || frame[24] != 4) {
		return;
	}
	if (frame[25] != GAS_INITIAL_REQUEST && frame[25] != GAS_COMEBACK_REQUEST) {
		return;
	}

	body = 27;
	query_len = 0;
	if (frame[25] == GAS_INITIAL_REQUEST) {
		if (body + 2 > len || frame[body] != WLAN_EID_ADV_PROTO) {
			return;
		}
		adv_len = frame[body + 1];
		body += 2 + adv_len;
		if (body + 2 > len) {
			return;
		}
		query_len = frame[body] | (frame[body + 1] << 8);
		body += 2;
		if (body + query_len > len || query_len > sizeof(gas_job.query)) {
			return;
		}
	}

	k_spinlock_key_t key = k_spin_lock(&gas_job.lock);

	if (gas_job.pending) {
		k_spin_unlock(&gas_job.lock, key);
		return;
	}
	memcpy(gas_job.sta, frame + 10, 6);
	gas_job.dialog = frame[26];
	gas_job.action = frame[25];
	gas_job.query_len = query_len;
	if (query_len > 0) {
		memcpy(gas_job.query, frame + body, query_len);
	}
	gas_job.pending = true;
	k_spin_unlock(&gas_job.lock, key);
	k_work_submit(&gas_work);
}

static int install_ies(bool append_rsn)
{
	uint8_t ies[sizeof(hs20_ies) + sizeof(rsn_ie)];
	size_t len = sizeof(hs20_ies);
	int err;

	memcpy(ies, hs20_ies, len);
	if (append_rsn) {
		memcpy(ies + len, rsn_ie, sizeof(rsn_ie));
		len += sizeof(rsn_ie);
	}

	err = esp_wifi_set_appie_internal(APPIE_BEACON, ies, len, 0);
	if (err) {
		LOG_ERR("beacon IE install failed (%d)", err);
		return err;
	}
	err = esp_wifi_set_appie_internal(APPIE_PROBE_RSP, ies, len, 0);
	if (err) {
		LOG_ERR("probe response IE install failed (%d)", err);
		return err;
	}
	return 0;
}

/* Ask the stack to advertise WPA2-Enterprise. That sets the privacy bit and
 * the RSN element phones require before they will query a Hotspot 2.0 AP.
 * Association still fails later: nothing here completes 802.1X.
 */
static int advertise_wpa2_enterprise(void)
{
	wifi_config_t cfg;
	esp_err_t err;

	err = esp_wifi_get_config(WIFI_IF_AP, &cfg);
	if (err != ESP_OK) {
		LOG_ERR("AP config read failed (%d)", err);
		return -EIO;
	}
	cfg.ap.authmode = WIFI_AUTH_WPA2_ENTERPRISE;
	cfg.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
	cfg.ap.pmf_cfg.capable = true;
	cfg.ap.pmf_cfg.required = true;
	err = esp_wifi_set_config(WIFI_IF_AP, &cfg);
	if (err != ESP_OK) {
		LOG_WRN("stack will not advertise WPA2-Enterprise (%d); appending an RSN element", err);
		return -EIO;
	}
	return 0;
}

static int enable_gas(void)
{
	wifi_promiscuous_filter_t filter = {.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT};
	esp_err_t err;

	err = esp_wifi_set_promiscuous_filter(&filter);
	if (err != ESP_OK) {
		LOG_ERR("promiscuous filter failed (%d)", err);
		return -EIO;
	}
	err = esp_wifi_set_promiscuous_rx_cb(promiscuous_cb);
	if (err != ESP_OK) {
		LOG_ERR("promiscuous callback failed (%d)", err);
		return -EIO;
	}
	err = esp_wifi_set_promiscuous(true);
	if (err != ESP_OK) {
		LOG_ERR("promiscuous mode failed (%d)", err);
		return -EIO;
	}
	return 0;
}

static int configure_ipv4(struct net_if *iface)
{
	struct net_in_addr addr;
	struct net_in_addr mask;

	if (net_addr_pton(NET_AF_INET, AP_IP, &addr) || net_addr_pton(NET_AF_INET, AP_MASK, &mask)) {
		return -EINVAL;
	}
	net_if_ipv4_set_gw(iface, &addr);
	if (net_if_ipv4_addr_add(iface, &addr, NET_ADDR_MANUAL, 0) == NULL) {
		return -EIO;
	}
	if (!net_if_ipv4_set_netmask_by_addr(iface, &addr, &mask)) {
		return -EIO;
	}
	addr.s4_addr[3] = 10;
	if (net_dhcpv4_server_start(iface, &addr) != 0) {
		return -EIO;
	}
	return 0;
}

int main(void)
{
	struct net_if *iface = net_if_get_default();
	static const uint8_t ssid[] = SSID;
	struct wifi_connect_req_params ap = {
		.ssid = ssid,
		.ssid_length = sizeof(ssid) - 1,
		.channel = 6,
		.band = WIFI_FREQ_BAND_2_4_GHZ,
		.security = WIFI_SECURITY_TYPE_NONE,
	};
	int ret;
	int plmn_len;

	plmn_len = plmn_ids_to_anqp(plmn_ids, ARRAY_SIZE(plmn_ids), anqp_3gpp, sizeof(anqp_3gpp));
	if (plmn_len < 0) {
		LOG_ERR("PLMN list encode failed (%d)", plmn_len);
		return 0;
	}
	anqp_3gpp_len = (uint16_t)plmn_len;

	k_work_init(&gas_work, gas_work_fn);
	status_led_init();

	if (iface == NULL) {
		LOG_ERR("no network interface");
		return 0;
	}
	ret = configure_ipv4(iface);
	if (ret) {
		LOG_ERR("IPv4 setup failed (%d)", ret);
		return 0;
	}

	ret = net_mgmt(NET_REQUEST_WIFI_AP_ENABLE, iface, &ap, sizeof(ap));
	if (ret) {
		LOG_ERR("AP enable failed (%d)", ret);
		return 0;
	}
	if (esp_read_mac(bssid, ESP_MAC_WIFI_SOFTAP) != ESP_OK) {
		LOG_ERR("softAP MAC unavailable");
		return 0;
	}
	if (install_ies(advertise_wpa2_enterprise() != 0) || enable_gas()) {
		return 0;
	}

	LOG_INF("SSID %s  channel 6  " MACSTR, SSID, bssid[0], bssid[1], bssid[2], bssid[3],
		bssid[4], bssid[5]);
	LOG_INF("Hotspot 2.0 release 2, chargeable public, WPA2-Enterprise advertisement");
	LOG_INF("T-Mobile selectors: PLMN 310-260, realm wlan.mnc260.mcc310.3gppnetwork.org");
	LOG_INF("domain t-mobile.com; dummy consortium OIs remain in the beacon");
	LOG_INF("AP at %s, no 802.1X authenticator and no upstream internet", AP_IP);
	LOG_INF("a phone that answers the beacon prints a banner and blinks GPIO2");
	return 0;
}
