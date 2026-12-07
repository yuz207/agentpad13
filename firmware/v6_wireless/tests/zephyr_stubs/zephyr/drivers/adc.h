#pragma once
#include <zephyr/test_stub_common.h>

struct adc_dt_spec { int dummy; };
struct adc_sequence { void *buffer; size_t buffer_size; };

#define ADC_DT_SPEC_GET(node) {0}

bool adc_is_ready_dt(const struct adc_dt_spec *spec);
int adc_channel_setup_dt(const struct adc_dt_spec *spec);
int adc_sequence_init_dt(const struct adc_dt_spec *spec, struct adc_sequence *sequence);
int adc_read_dt(const struct adc_dt_spec *spec, struct adc_sequence *sequence);
int adc_raw_to_millivolts_dt(const struct adc_dt_spec *spec, int32_t *value);
