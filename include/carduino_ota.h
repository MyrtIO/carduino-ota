#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum carduino_ota_error_code_t {
	OTA_ERROR_AUTH,
	OTA_ERROR_BEGIN,
	OTA_ERROR_CONNECT,
	OTA_ERROR_RECEIVE,
	OTA_ERROR_END,
	OTA_ERROR_UNKNOWN
} carduino_ota_error_code_t;

typedef void (*carduino_ota_on_start_t)(void *user_data);
typedef void (*carduino_ota_on_end_t)(void *user_data);
typedef void (*carduino_ota_on_progress_t)(
	unsigned int progress,
	unsigned int total,
	unsigned int percent,
	void *user_data
);
typedef void (*carduino_ota_on_error_t)(
	carduino_ota_error_code_t error,
	const char *error_str,
	void *user_data
);

typedef struct carduino_ota_handlers_t {
	carduino_ota_on_start_t on_start;
	carduino_ota_on_progress_t on_progress;
	carduino_ota_on_end_t on_end;
	carduino_ota_on_error_t on_error;
} carduino_ota_handlers_t;

typedef struct carduino_ota_config_t {
	const char *hostname;
	carduino_ota_handlers_t handlers;
	void *user_data;
} carduino_ota_config_t;

void carduino_ota_init(const carduino_ota_config_t *cfg);
void carduino_ota_reconfigure(const carduino_ota_config_t *cfg);
void carduino_ota_loop(void);

#ifdef __cplusplus
}
#endif
