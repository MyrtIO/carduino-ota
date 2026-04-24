#include "carduino_ota.h"
#include <cwifi_manager.h>

#include <ArduinoOTA.h>
#include <Arduino.h>
#include <string.h>

static carduino_ota_config_t cfg;
static bool has_cfg = false;
static bool started = false;

static bool ota_network_available(void) {
	return cwifi_sta_is_connected() || cwifi_ap_is_enabled();
}

static carduino_ota_error_code_t ota_error_to_code(ota_error_t error) {
	switch (error) {
	case OTA_AUTH_ERROR:
		return OTA_ERROR_AUTH;
	case OTA_BEGIN_ERROR:
		return OTA_ERROR_BEGIN;
	case OTA_CONNECT_ERROR:
		return OTA_ERROR_CONNECT;
	case OTA_RECEIVE_ERROR:
		return OTA_ERROR_RECEIVE;
	case OTA_END_ERROR:
		return OTA_ERROR_END;
	default:
		return OTA_ERROR_UNKNOWN;
	}
}

static const char *ota_error_to_str(carduino_ota_error_code_t error) {
	switch (error) {
	case OTA_ERROR_AUTH:
		return "auth";
	case OTA_ERROR_BEGIN:
		return "begin";
	case OTA_ERROR_CONNECT:
		return "connect";
	case OTA_ERROR_RECEIVE:
		return "receive";
	case OTA_ERROR_END:
		return "end";
	default:
		return "unknown";
	}
}

static bool ota_hostname_valid(void) {
	return has_cfg && cfg.hostname != NULL && cfg.hostname[0] != '\0';
}

static void ota_apply_handlers(void) {
	ArduinoOTA.onStart([]() {
		if (cfg.handlers.on_start != NULL) {
			cfg.handlers.on_start(cfg.user_data);
		}
	});

	ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
		if (total == 0) {
			return;
		}

		unsigned int percent = (unsigned int)(((uint64_t)progress * 100U) / total);
		if (percent > 100U) {
			percent = 100U;
		}

		if (cfg.handlers.on_progress != NULL) {
			cfg.handlers.on_progress(progress, total, percent, cfg.user_data);
		}
	});

	ArduinoOTA.onEnd([]() {
		if (cfg.handlers.on_end != NULL) {
			cfg.handlers.on_end(cfg.user_data);
		}
	});

	ArduinoOTA.onError([](ota_error_t error) {
		carduino_ota_error_code_t code = ota_error_to_code(error);

		if (cfg.handlers.on_error != NULL) {
			cfg.handlers.on_error(code, ota_error_to_str(code), cfg.user_data);
		}
	});
}

static void ota_start(void) {
	if (started || !ota_hostname_valid()) {
		return;
	}

	ArduinoOTA.setHostname(cfg.hostname);
	ota_apply_handlers();

	ArduinoOTA.begin();
	started = true;
}

static void ota_stop(void) {
	if (!started) {
		return;
	}

	ArduinoOTA.end();
	started = false;
}

static void ota_set_config(const carduino_ota_config_t *c) {
	if (c == NULL) {
		memset(&cfg, 0, sizeof(cfg));
		has_cfg = false;
		return;
	}

	cfg = *c;
	has_cfg = true;
}

void carduino_ota_init(const carduino_ota_config_t *c) {
	ota_set_config(c);
}

void carduino_ota_reconfigure(const carduino_ota_config_t *c) {
	bool should_restart = started;

	if (should_restart) {
		ota_stop();
	}

	ota_set_config(c);

	if (should_restart && ota_network_available()) {
		ota_start();
	}
}

void carduino_ota_loop(void) {
	if (!ota_network_available()) {
		ota_stop();
		return;
	}

	if (!started) {
		ota_start();
	}

	if (started) {
		ArduinoOTA.handle();
	}
}
