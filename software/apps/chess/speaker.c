// Inspiration taken from Lab 5 - Audio and Servo

#include "speaker.h"

#include "nrf_pwm.h"
#include "nrfx_pwm.h"
#include "nrf_delay.h"
#include "microbit_v2.h"

// PWM Instance
static const nrfx_pwm_t PWM_INST = NRFX_PWM_INSTANCE(0);
static bool pwm_initialized = false;

// Single duty-cycle sample
static nrf_pwm_values_common_t seq_data[1] = {0};

static nrf_pwm_sequence_t pwm_seq = {
    .values.p_common = seq_data,
    .length = 1,
    .repeats = 0,
    .end_delay = 0
};

// Helpers

static void speaker_stop(void) {
    nrfx_pwm_stop(&PWM_INST, true);
}

static void speaker_play_tone(uint16_t freq, uint16_t ms) {
    if (freq == 0) {
        speaker_stop();
        nrf_delay_ms(ms);
        return;
    }

    uint32_t countertop = 500000 / freq;  // base clock 500kHz

    NRF_PWM0->COUNTERTOP = countertop;
    seq_data[0] = countertop / 2;  // 50% duty cycle

    nrfx_pwm_simple_playback(&PWM_INST, &pwm_seq, 1, NRFX_PWM_FLAG_LOOP);

    nrf_delay_ms(ms);
    speaker_stop();
}

void speaker_init(void) {
    if (pwm_initialized) return;

    nrfx_pwm_config_t config = {
        .output_pins = {
            SPEAKER_OUT,
            NRFX_PWM_PIN_NOT_USED,
            NRFX_PWM_PIN_NOT_USED,
            NRFX_PWM_PIN_NOT_USED
        },
        .irq_priority = APP_IRQ_PRIORITY_LOW,
        .base_clock = NRF_PWM_CLK_500kHz,
        .count_mode = NRF_PWM_MODE_UP,
        .top_value = 100,
        .load_mode = NRF_PWM_LOAD_COMMON,
        .step_mode = NRF_PWM_STEP_AUTO
    };

    nrfx_pwm_init(&PWM_INST, &config, NULL);
    pwm_initialized = true;
}

// Tones - Taken straight from ChatGPT

// Startup cheerful arpeggio
void speaker_play_startup(void) {
    speaker_play_tone(523, 120);  // C5
    speaker_play_tone(659, 120);  // E5
    speaker_play_tone(784, 150);  // G5
    speaker_play_tone(1046, 180); // C6
}

// Great move — rising tones
void speaker_play_good_move(void) {
    speaker_play_tone(600, 100);
    speaker_play_tone(750, 100);
    speaker_play_tone(900, 150);
}

// Meh move — neutral beep
void speaker_play_meh_move(void) {
    speaker_play_tone(500, 150);
}

// Bad move — descending tones
void speaker_play_bad_move(void) {
    speaker_play_tone(500, 120);
    speaker_play_tone(350, 120);
    speaker_play_tone(200, 150);
}

// Zugzwang — tritone wobble (eerie)
void speaker_play_zugzwang(void) {
    speaker_play_tone(700, 120);
    speaker_play_tone(495, 120);  // tritone down
    speaker_play_tone(700, 100);
    speaker_play_tone(495, 100);
}

// White wins — fanfare
void speaker_play_game_over_white(void) {
    speaker_play_tone(784, 120);  // G5
    speaker_play_tone(988, 120);  // B5
    speaker_play_tone(1175, 180); // D6
}

// Black wins — fail jingle
void speaker_play_game_over_black(void) {
    speaker_play_tone(400, 150);
    speaker_play_tone(300, 150);
    speaker_play_tone(200, 200);
}

// Suggestion cue — simple melodic chime
void speaker_play_suggestion_cue(void) {
    speaker_play_tone(600, 100);
    speaker_play_tone(700, 100);
    speaker_play_tone(900, 120);
    speaker_play_tone(1100, 120);
}