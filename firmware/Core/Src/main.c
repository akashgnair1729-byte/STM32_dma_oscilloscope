#include "stm32f4xx.h"
#include "systick.h"
#include "uart.h"
#include "scope.h"
#include "wavegen.h"
#include "frame.h"
#include "cmd.h"
#include "ui.h"
int main(void)
{
    systick_init();
    ui_init();
    uart2_init();
    scope_init(20000);
    wave_init();

    uint32_t last_tx = 0;
    I2C1->CCR   = I2C_CCR_FS | 14U;   /* fast mode: 16 MHz / (3 x 14) = 381 kHz */
    I2C1->TRISE = 5U;                 /* 300 ns max rise time */
    for (;;) {
        cmd_poll();
        ui_task();
        wave_task();
        if (scope_poll() && (millis() - last_tx >= 200U)) {
            last_tx = millis();
            frame_send_waveform(scope_rate());
        }
    }
}
