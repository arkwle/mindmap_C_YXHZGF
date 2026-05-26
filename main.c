#include "mindset.h"
#include "lvgl.h"
#include "safety_protection.h"

extern lv_obj_t *main_screen;

int main()
{
		sys_init();
		SysTick_Config(SystemCoreClock / 1000);
 
		rcu_periph_clock_enable(RCU_GPIOA);
		gpio_mode_set(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
		gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
		gpio_bit_set(GPIOA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);

		lv_init();
		lv_port_disp_init();
		lv_port_indev_init();
		// 设置长按时间500ms
		lv_indev_t *indev = lv_indev_get_act();
		if (indev && indev->driver) indev->driver->long_press_time = 500;

		// 初始化安全防护系统
		safety_init();

	  LV_FONT_DECLARE(chinese_font_24);
    lv_obj_set_style_text_font(lv_scr_act(), &chinese_font_24, 0);


	  set_main_screen();
	  

		while(1){

				delay_us(2000);
				lv_timer_handler();                                                                                             

		}
		return 0;
}
