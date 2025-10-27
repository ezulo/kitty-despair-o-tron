#include <stdio.h>
#include <stdint.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"
#include "esp_log.h"
#include "sdkconfig.h"

#include "am312_pir.h"
#include "buzzer.h"
#include "linear_actuator.h"

// #define macros etc.
#include "project_config.h"

#define HIGH 1
#define LOW  0
#define MAX_BUZZ_EVENTS 10

static int64_t xx_time_get_time() {
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000LL + (tv.tv_usec / 1000LL));
}

typedef struct {
    QueueHandle_t buzzer_event_queue;
} application_state_t;

static void indicate_sensor_pulse(uint8_t delay) {
    if (!LED_PULSE_ENABLED) return;
    gpio_set_level(GPIO_LED_PULSE, HIGH);
    vTaskDelay(LED_PULSE_DELAY / portTICK_PERIOD_MS);
    gpio_set_level(GPIO_LED_PULSE, LOW);
}

static void indicator_pins_init() {
    gpio_reset_pin(GPIO_LED_PULSE);
    gpio_reset_pin(GPIO_LED_ALARM);
    if (LED_PULSE_ENABLED) gpio_set_direction(GPIO_LED_PULSE, GPIO_MODE_OUTPUT);
    /* Set the GPIO as a push/pull output */
    if (LED_ALARM_ENABLED) gpio_set_direction(GPIO_LED_ALARM, GPIO_MODE_OUTPUT);
}

static void throw_alarm(QueueHandle_t buzzer_event_queue, linear_actuator_t actuator) {
    if (LED_ALARM_ENABLED) gpio_set_level(GPIO_LED_ALARM, HIGH);
    if (BUZZER_ENABLED && buzzer_event_queue != NULL) {
        uint8_t msg = BUZZ_LONG;
        xQueueSend(buzzer_event_queue, &msg, 0);
    }
    // TODO: have a timer keep modulate the vTaskDelay after this if block
    if (LINEAR_ACTUATOR_ENABLED && actuator != NULL) {
        // TODO: we should move extend / retract into linear actuator code
        linear_actuator_power(actuator, true);
        linear_actuator_polarity(actuator, true);
        vTaskDelay(LINEAR_ACTUATOR_DELAY / portTICK_PERIOD_MS);
        linear_actuator_power(actuator, false);
        vTaskDelay(ALARM_DURATION_MS / portTICK_PERIOD_MS);
        linear_actuator_power(actuator, true);
        linear_actuator_polarity(actuator, false);
        vTaskDelay(LINEAR_ACTUATOR_DELAY / portTICK_PERIOD_MS);
        linear_actuator_power(actuator, false);
    }
    vTaskDelay((ALARM_COOLDOWN_MS - ALARM_DURATION_MS) / portTICK_PERIOD_MS);
    printf("Re-armed.\n");
    if (LED_ALARM_ENABLED) gpio_set_level(GPIO_LED_ALARM, LOW);
}

void proc_main(void* parameters) {
    application_state_t* state = (application_state_t*) parameters;
    int sensor_reading;
    uint8_t msg;
    uint8_t counter = 0;
    am312_pir_sensor_t sensor;
    linear_actuator_t actuator = NULL;
    if (SENSOR_ENABLED) {
        sensor = am312_pir_sensor_init(GPIO_AM312_INPUT);
        if (!sensor) {
            printf("Critical error (sensor null)\n");
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            return;
        }
    }
    if (LINEAR_ACTUATOR_ENABLED) {
        printf("linear_actuator_init\n");
        actuator = linear_actuator_init(GPIO_LINEAR_ACTUATOR_POWER, GPIO_LINEAR_ACTUATOR_DIR);
    }
    while (1) {
        uint32_t delay = PING_DELAY;
        if (LED_PULSE_ENABLED) {
            indicate_sensor_pulse(LED_PULSE_DELAY);
            delay -= LED_PULSE_DELAY;
        }
        if (SENSOR_ENABLED) {
            sensor_reading = am312_pir_sensor_detect(sensor);
        } else {
            // If the sensor is disabled, simulate alarm distance detection
            uint8_t simulated_delay = 100;
            vTaskDelay(simulated_delay / portTICK_PERIOD_MS);
            delay -= simulated_delay;
            printf("Sensor disabled. Simulating detection.\n");
            sensor_reading = 1;
        }
        if (LED_PULSE_ENABLED) gpio_set_level(GPIO_LED_PULSE, LOW);
        if (sensor_reading > 0) {
            printf("Sensor reading detected movement.\n");
            if (counter++ < ALARM_THRESHOLD) {
                // TODO: add option to enable / disable short buzzes
                if (BUZZER_ENABLED) {
                    msg = BUZZ_SHORT;
                    xQueueSend(state->buzzer_event_queue, &msg, 0);
                }
            } else {
                printf("Alarm state invoked. Timestamp: %lld\n", xx_time_get_time());
                throw_alarm(state->buzzer_event_queue, actuator);
                counter = 0;
            }
        } else {
            counter = 0;
        }
        vTaskDelay(delay / portTICK_PERIOD_MS);
    }
}

void proc_buzzer(void* parameters) {
    application_state_t* state = (application_state_t*) parameters;
    buzzer_t buzzer_device = buzzer_init(GPIO_BUZZER);
    if (buzzer_device == NULL) {
        printf("Buzzer device came back null!\n");
        return;
    }
    if (buzzer_listen(buzzer_device, state->buzzer_event_queue) != ESP_OK) {
        printf("Failed to listen on buzzer!\n");
        return;
    }
}

void app_main(void) {
    application_state_t* state = malloc(sizeof(application_state_t));
    state->buzzer_event_queue = xQueueCreate(MAX_BUZZ_EVENTS, sizeof(uint8_t));
    indicator_pins_init();
    //xTaskCreate(&proc_test, "proc_test", 8*1024, (void*)state, 0, NULL);
    xTaskCreate(&proc_main, "proc_main", 8*1024, (void*)state, 0, NULL);
    xTaskCreate(&proc_buzzer, "proc_buzzer", 8*1024, (void*)state, 0, NULL);
}
