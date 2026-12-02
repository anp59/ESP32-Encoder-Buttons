#ifndef _ENCODER_BUTTONS_H
#define _ENCODER_BUTTONS_H

/*
 * MIT License
 *
 * Copyright (c) 2026 anp59
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

 /* 
 * Author of the original timer procedure and routines: Peter Dannegger (Mikrocontroller.net, danni@specs.de)
 * Article Tastenentprellung and Drehgeber:
 * https://www.mikrocontroller.net/articles/Entprellung#Debounce-Makro_von_Peter_Dannegger
 * adapted for ESP32 by anp59 (2018/2024/2026)
 */


#include <Arduino.h>
#include <esp32-hal-log.h>

/* 
 * If the double-click functionality is not needed, it can be disabled in the program using
 * #define ENC_BTN_NO_DBL_CLICK 
 * By default, the double-click speed is set to approximately 320 ms. 
 * If necessary, it can be doubled toapproximately 640 ms using
 * #define ENC_BTN_SLOW_DBL_CLICK
 */

 /*
### GPIO-Mapping
The library uses an internal uint32_t value to map the GPIOs. One bit per GPIO.
The mapping of the GPIOs to the bit positions was determined by taking into account 
which GPIOs are internally assigned or unavailable, in order to make as many GPIOs as possible usable. 


#### GPIO ESP32
32 GPIOs (0-19, 21-23, 25-27, 32-36, 39) 
GPIO pins 20, 24, 28, 29, 30, and 31 are internally connected within the module and are not exposed externally. 
GPIO pins 37 and 38 are available only on the module, not on standard boards. 
GPIO 34-36 and GPIO 39 are only input pins, no internal software controlled pullup/pulldown resistors
 

#### GPIO ESP32-S3
32 GPIOs (0-21, 39-48

GPIO 22..25 are physically present on the ESP32-S3 chip.
GPIO 26..32 are used for the In-Package Flash / PSRAM (davoid in general)
GPIO 33..37 are used with modules featuring Octal Flash / PSRAM
GPIO38 Since only 32 bits are available for buttons, GPIO38 is not currently being polled. If necessary, the GPIO mapping must be adjusted. 
39..48

GPIO 34..39 no internal software controlled pullup/pulldown resistors
bitpositions in mask:    0..21 -> GPIO 0..21
                        22..31 -> GPIO 39..48  
 */

#define ACTIVE_LOW	false
#define	ACTIVE_HIGH	true

#define MAX_ENC_CNT     2       // maximum number of encoders 
#define TIMER_TICK      1	    // Timer Tick = Query interval for encoders in ms
#define TIMER_TICK_KEY  10      // Query interval for buttons in ms
#define REPEAT_START    1200    // time threshold for detect long pressed (after 800ms)
                                // The REPEAT_START (long click) delay is increased by this amount 
                                // if the dblclick property is enabled for the button.
#define REPEAT_NEXT     400     // repetition keypressed (every 300ms)

#ifdef ENC_BTN_NO_DBL_CLICK
    #define ENABLE_DBL_CLICK_FUNC 0
#else
    #define ENABLE_DBL_CLICK_FUNC 1
    #ifdef ENC_BTN_SLOW_DBL_CLICK   
        #define DBLCLK_SLOW 1     // double click speed 1 = ca. 600ms (SLOW), default = 300ms (FAST).
    #else
        #define DBLCLK_SLOW 0
    #endif
#endif


typedef uint32_t mask_t;  // bitmask type -> 32 GPIO can be used for buttons or encoder

struct enc_data_t {
    mask_t phase_a_mask = 0;
    mask_t phase_b_mask = 0;
    int16_t last_val = 0;
    volatile int16_t enc_delta = 0;
}; 

// static base class
class EncBtn {
    public:
        static void begin();    // setup and start interrupt routine (key polling)
        static void end();	    // deactivate interrupt routine (Key polling can be disabled, for example, during time-critical program segments)
        static bool isActive() { return (timer != NULL); } // check whether key polling is active
        static void getDebugInfo(Stream *print, mask_t btn);
    protected: 
        static mask_t all_keys_mask;
        static mask_t activ_high_mask;
        static mask_t repeat_mask;
        static mask_t dbl_clk_mask;
        static mask_t all_enc_mask;
        static enc_data_t enc_data[MAX_ENC_CNT];
        static int16_t encode_read(int enc_idx, int steps);
        
        static volatile mask_t key_state;			// internal debounced key state: bit = 1: key pressed at the moment
        static volatile mask_t key_press;			// bit = 1: key press was detected, not yet read by application 
        static volatile mask_t key_release;			// bit = 1: key release was detected, not yet read by application 
        static volatile mask_t key_rpt;		        // bit = 1: key long press (after REPEAT_START) or repeat (every REPEAT_NEXT) was detected, not yet read by application
        static volatile mask_t key_dbl_clk;
        static volatile mask_t dctimer;
        static volatile mask_t rpt_flag;
    
        mask_t get_key_press(mask_t key_mask);		// (atomic function) read key_press and reset
        mask_t get_key_release(mask_t key_mask);	// (atomic function) read key_release and reset
        mask_t get_key_rpt(mask_t key_mask);        // (atomic function) read key_rpt and reset 
        mask_t get_key_short(mask_t key_mask);      // (atomic function) read key_press and reset if key_state == 0 (key no longer pressed)     
        mask_t get_key_long(mask_t key_mask);       // read key_press and clear 
        mask_t get_key_long_r(mask_t key_mask);
        mask_t get_key_rpt_l(mask_t key_mask);	
         //#if ENABLE_DBL_CLICK_FUNC
            mask_t get_key_dbl_clk(mask_t key_mask); 
        //#endif    
        mask_t get_keygroup_press(mask_t key_mask);
        mask_t get_key_state(mask_t key_mask);
                
        mask_t add_button(int gpio, bool dblclk, bool repeat, bool active_high);
        void remove_button(mask_t button);
        int add_encoder(mask_t phase_maskA, mask_t phase_maskB); // returns encoder index, -1 if number of encoders > MAX_ENC_CNT
        void remove_encoder(int enc_idx);
    private:
        static hw_timer_t * timer;
        static portMUX_TYPE timer_mux;
        // Helper function for reading GPIO statuses. Includes a mapping for GPIO numbers 32 and higher to the internal 32-bit mask 
        static mask_t read_in_regs(); 
        // interrupt routine      
        static void IRAM_ATTR on_timer();
};


class Button : EncBtn {
    protected:
        mask_t button;
        bool button_active_high;
        int gpio_nr;
    public:
        Button() = delete;
        Button(int gpio, bool dblclk = false, bool long_repeat = false, bool active_high = ACTIVE_LOW);
        ~Button();
        Button(const Button &) = delete;
        Button& operator=(const Button &) = delete;
        explicit operator bool()const{ return (button != 0); }
        mask_t getButtonMask() const { return button; }
        bool pressed() { return (bool)get_key_press(button); }
        bool state() { return (bool)get_key_state(button); }
        bool released() { return (bool)get_key_release(button); }
        bool shortPressed() { return (bool)get_key_short(button); }
        bool longPressed() { return (bool)get_key_long(button); }
        bool repeated() { return (bool)(get_key_rpt(button)); } 
        bool pressedAndRepeat() { return (bool)(get_key_press(button) || get_key_rpt(button)); }  // short press + repeat after start time
        bool longPressedAndRepeat() { return (bool)(get_key_rpt_l(button) || get_key_long_r(button)  ); } // only repeat after start time, funktioniert nur in der Reihenfolge rpt_l || long_r
         //#if ENABLE_DBL_CLICK_FUNC
            bool doublePressed() { return (bool)get_key_dbl_clk(button); }
            void setDblClk(bool dblclk)  { dblclk ? dbl_clk_mask |= button : dbl_clk_mask & ~button; }
        //#endif
        void setRepeat(bool long_repeat) { long_repeat ? repeat_mask |= button : repeat_mask & ~button; }
};


class ButtonGroup : EncBtn {
    protected:
        mask_t button_group;
    public:
        ButtonGroup(const Button &ib1, const Button &ib2) { button_group = ib1.getButtonMask() | ib2.getButtonMask(); }
        ButtonGroup(const ButtonGroup &) = delete;
        ButtonGroup& operator=(const ButtonGroup &) = delete;
        explicit operator bool()const{ return (button_group != 0); }
        mask_t getButtonMask() const { return button_group; }
        bool pressed() { return (bool)get_keygroup_press(button_group); }
};


class Encoder : EncBtn {
    protected:
        mask_t phaseA_mask;
        mask_t phaseB_mask;
        bool encoder_active_high;
        int enc_steps;
        int enc_index;
        enc_data_t getEncoderData(int idx) { return EncBtn::enc_data[idx]; } 
        int16_t enc_value;
        int16_t low_value_limit;
        int16_t high_value_limit;
        void apply_limits();
    public:
        // steps = steps per encodervalue: 1, 2 or 4 (typical KY-040 = 4, *ALPS = 2)
        // low = lowest encodervalue
        // high: highest encodervalue 
        // start: initial value 
        Encoder(int gpio_A, int gpio_B, int steps, int16_t low = 0, int16_t high = 10, int16_t start = 0, bool active_high = ACTIVE_LOW); 
        ~Encoder();
        Encoder(const Encoder &) = delete;
        Encoder& operator=(const Encoder &) = delete;
        explicit operator bool()const{ return !(enc_index < 0); }
        int16_t readDelta();
        bool readValue(int16_t &value);
        bool readValue();
        int16_t getValue() { return enc_value; }
        void setValue(int16_t start); 
        void setLimits(int16_t low, int16_t high, int16_t start);
};
#endif  // _ENCODER_BUTTONS_H
