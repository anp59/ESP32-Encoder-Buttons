// 
// Quelle: Peter Dannegger 
// adapted for ESP32 family by anp59
//

#include "Encoder_Buttons.h"
   
/* Das Präprozessor-Makro ARDUINO_ARCH_ESP32 gilt pauschal für alle Mikrocontroller 
 * der gesamten ESP32-Familie, sofern sie über den offiziellen Espressif Arduino-ESP32 Core
 * kompiliert werden.  
 */
#if defined(ARDUINO_ARCH_ESP32)  

// Example
void EncBtn::getDebugInfo(Stream *print, mask_t btn) { 
    (*print).printf("DebugInfo!\n"); 
    (*print).printf("BTN: %04X in keypress = %d\n", key_press);
}

mask_t EncBtn::all_keys_mask = 0;
mask_t EncBtn::activ_high_mask = 0;
mask_t EncBtn::repeat_mask = 0;
mask_t EncBtn::dbl_clk_mask = 0;
mask_t EncBtn::all_enc_mask = 0;
enc_data_t EncBtn::enc_data[MAX_ENC_CNT];

volatile mask_t EncBtn::key_press = 0;			// key press detect
volatile mask_t EncBtn::key_release = 0;
volatile mask_t EncBtn::key_state = 0;			// debounced and inverted key state: bit = 1: key pressed, 
                                                // Keys that are pressed at startup or upon a reset are detected. 
                                                // If this is not desired, key_state must be initialized to ~0 (all bits set). 
volatile mask_t EncBtn::key_rpt = 0;		    // debounced and inverted key state: bit = 1: key long press and repeat
volatile mask_t EncBtn::key_dbl_clk = 0;
volatile mask_t EncBtn::dctimer = 0;
volatile mask_t EncBtn::rpt_flag = 0;

hw_timer_t * EncBtn::timer = NULL;
portMUX_TYPE EncBtn::timer_mux = portMUX_INITIALIZER_UNLOCKED;


mask_t EncBtn::get_key_press(mask_t key_mask) {
	portENTER_CRITICAL(&EncBtn::timer_mux);
	key_mask &= (key_press & ~dctimer);       // a keypress is only correct detectable if the dblclk timer is stopped
	key_press = key_press ^ key_mask;           // clear key(s)
	portEXIT_CRITICAL(&EncBtn::timer_mux);
	return key_mask;
}

mask_t EncBtn::get_key_release(mask_t key_mask) {
    portENTER_CRITICAL(&EncBtn::timer_mux);
    key_mask &= key_release;                // read key(s)
    key_release = key_release ^ key_mask;   // clear key(s)
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return key_mask;
}

mask_t EncBtn::get_key_rpt(mask_t key_mask) {
    portENTER_CRITICAL(&EncBtn::timer_mux);
    key_mask &= key_rpt;
    key_rpt = key_rpt ^ key_mask;
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return key_mask;
}

mask_t EncBtn::get_key_short(mask_t key_mask) {
    return get_key_press(~key_state & key_mask) & (~rpt_flag & key_mask);   // The rpt_flag check prevents the last repeat from being recognized as short_pressed 
}    

mask_t EncBtn::get_key_long(mask_t key_mask) {
        return get_key_press(get_key_rpt(key_mask));
}
    
mask_t EncBtn::get_key_long_r(mask_t key_mask) { // if repeat function needed
  return get_key_press(get_key_rpt(key_press & key_mask ));
}

mask_t EncBtn::get_key_rpt_l(mask_t key_mask) {  // if long function needed
  return get_key_rpt(key_press & key_mask);
}

 //#if ENABLE_DBL_CLICK_FUNC
    mask_t EncBtn::get_key_dbl_clk(mask_t key_mask) {
        portENTER_CRITICAL(&EncBtn::timer_mux);
        if (key_mask &= key_dbl_clk) {              // read key(s)
            key_dbl_clk = key_dbl_clk ^ key_mask;   // clear key(s)
            key_press = key_press ^ key_mask;
        }
        portEXIT_CRITICAL(&EncBtn::timer_mux);
        return key_mask;    
    }
//#endif

mask_t EncBtn::get_keygroup_press( mask_t key_mask ) {
    portENTER_CRITICAL(&EncBtn::timer_mux);
    if ( (key_state & key_mask) == key_mask ) {
        if ( (key_press & key_mask) == key_mask) {
            key_press = key_press ^ key_mask;   // clear keys 
        }
        else key_mask = 0;
    }
    else key_mask = 0;
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return key_mask;
}

mask_t EncBtn::get_key_state(mask_t key_mask) {
    portENTER_CRITICAL(&EncBtn::timer_mux);
    key_mask =  (key_state & key_mask);
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return key_mask;
}

mask_t EncBtn::add_button(int gpio, bool dblclk, bool long_repeat, bool active_high) {
    mask_t button = 0;
    int gpio_bit = -1;

#if CONFIG_IDF_TARGET_ESP32
    if (gpio >= 0 && gpio <= 27 && !(gpio == 20 || gpio == 24))
        gpio_bit= gpio;
    else {
        gpio_bit = gpio == 36 ? 20 : gpio == 39 ? 24 : (gpio >= 32 && gpio <= 35) ? gpio - 4 : -1; 
    } 
#elif CONFIG_IDF_TARGET_ESP32S3
    gpio_bit = (gpio >= 0 && gpio < 22) ? gpio : (gpio >= 39 && gpio <= 48) ? gpio - 17 : -1;
#elif CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6
    if (gpio >= 0 && gpio <= 21)
        gpio_bit= gpio;
#else
#error ESP32 Typ noch nicht unterstützt bzw. getestet!
#endif
    if (gpio_bit != -1) {
        if ( !(all_keys_mask & (mask_t)(1 << gpio_bit)) ) {
            all_keys_mask |= (button = (mask_t)1 << gpio_bit);
            if ( active_high ) activ_high_mask |= button;
            if ( long_repeat ) repeat_mask |= button;
            #if ENABLE_DBL_CLICK_FUNC
                if ( dblclk ) dbl_clk_mask |= button;
            #endif
            //If it is an INPUT-only GPIO (ESP32), an error message E (154) “gpio: gpio_pulldown_en(123): 
            //GPIO number error (input-only pad has no internal PD)” is output, depending on the setting. 
            pinMode(gpio, active_high ? INPUT_PULLDOWN : INPUT_PULLUP);
        }
    }
    return button;
}

void EncBtn::remove_button(mask_t button) {
    repeat_mask &= ~button;
    dbl_clk_mask &= ~button;
    all_keys_mask &= ~button;
    activ_high_mask &= ~button;
}


int EncBtn::add_encoder(mask_t phase_maskA, mask_t phase_maskB) {
    mask_t tmp;
    uint16_t new_val;
    int idx = -1;
    portENTER_CRITICAL(&EncBtn::timer_mux);
    for ( int i = 0; i < MAX_ENC_CNT; i++) {
        if ( enc_data[i].phase_a_mask == 0 ) {
            enc_data[i].phase_a_mask = phase_maskA;
            enc_data[i].phase_b_mask = phase_maskB;
            // init encoder
            tmp = read_in_regs();
            new_val = 0;
            if( tmp & phase_maskA ) new_val  = 3;
            if( tmp & phase_maskB ) new_val ^= 1;   // convert gray to binary
            enc_data[i].last_val = new_val;         // power on state
            enc_data[i].enc_delta = 0;
            // enable encoder GPIO in interrupt routine
            all_enc_mask |= phase_maskA | phase_maskB; 
            idx = i;
            break; // returns the index
        }
    }
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return idx;  // encoder not added 
}


void EncBtn::remove_encoder(int enc_idx) {
    portENTER_CRITICAL(&EncBtn::timer_mux);
    if ( enc_idx >= 0 && enc_idx < MAX_ENC_CNT ) {
        // disable encoder GPIO in timer interrupt routine
        all_enc_mask &= ~(enc_data[enc_idx].phase_a_mask | enc_data[enc_idx].phase_a_mask); 
        enc_data[enc_idx].phase_a_mask = 0;
        enc_data[enc_idx].phase_b_mask = 0;
    }
    portEXIT_CRITICAL(&EncBtn::timer_mux);
} 

// read 1, 2, or 4 step encoders
int16_t EncBtn::encode_read(int enc_idx, int steps) { 
    int16_t val;
    // atomic access to enc_delta, read counts since last call
    portENTER_CRITICAL(&EncBtn::timer_mux);
    val = enc_data[enc_idx].enc_delta;
    switch (steps) {
        case  1: enc_data[enc_idx].enc_delta = 0; break;
        case  2: enc_data[enc_idx].enc_delta = val & 1; val >>= 1; break;
        case  4: enc_data[enc_idx].enc_delta = val & 3; val >>= 2; break;
    }
    portEXIT_CRITICAL(&EncBtn::timer_mux);
    return val;
}

//****************************************************************************************************

// Helper function
// Reads the GPIOs in use and returns a mask_t value. If the PIN state has changed compared 
// to the previous debounced state ('key_state'), the corresponding bit is set.
// If GPIO numbers greater than 31 are used, this function also performs the corresponding mapping
// so that GPIOs greater than 32 can be mapped as well. (For ESP32, S2, S3, S31, ..) 

mask_t EncBtn::read_in_regs() {
    mask_t in1 = 0;
    mask_t in = REG_READ(GPIO_IN_REG);
    // GPIO-Mapping for all ESP32-Models with GPIO_IN1_REG (more than 32 GPIO)
    
    #if CONFIG_IDF_TARGET_ESP32
    if ( all_keys_mask & 0xF1100000 ) {	// GPIO >= 32 used?
        in1 = REG_READ(GPIO_IN1_REG);
           in1 = ((in1 & 0x0000000F) << 28) | ((in1 & 0x00000010) << 16) | ((in1 & 0x00000080) << 17);	// with GPIO 32/33 - 36/37 not available
    }
    in = ( key_state ^ ~( (in1 | ( in & ~0xF1100000 )) ^ activ_high_mask) ) & all_keys_mask;    //// key changed ?
    
    #elif CONFIG_IDF_TARGET_ESP32S3
    if ( all_keys_mask & 0xFFC00000 ) {	// GPIO-number >= 32 used -> read IN1_REG
        in1 = REG_READ(GPIO_IN1_REG);
        in1 = ((in1 & 0x0001FF80) << 15);
    }
    in = ( key_state ^ ~( (in1 | ( in & ~0xFFC00000 )) ^ activ_high_mask) ) & all_keys_mask;
    
    #elif CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6
    // default for all models with max 32 GPIO. C6, C5...
    // !! No validation or masking of invalid GPIOs takes place here.
    // If necessary, additional ESP32 models must be specified here.
    in = ( key_state ^ ~( (in1 | ( in & ~0xFFF00000 )) ^ activ_high_mask) ) & all_keys_mask; // GPIO0..21
    #else
        #error !! This ESP32-typ not tested yet!
    #endif
    return in;  
}

//****************************************************************************************************
// Timer-Interrupt-Routine, interval 1 ms 
// Diese Routine läuft auf dem Core, auf dem die Funktion EncBtn::begin() aufgerufen wird.
// Das ist der Fall, wenn ein ein Button- oder Encoder-Objekt definiert wird. Im normalen Arduino Code also auf Core 1. 

void IRAM_ATTR EncBtn::on_timer()
{
    static int ctInt;                   // counter for button query interval 10 ms
    mask_t in;	                        // gpio inputs    
    static mask_t ct0 =~0, ct1 =~0;	    // negated 2 bit counter for 40 ms debounce time, initialize with 0xFFFFFFFF
    static uint16_t rpt;                // repeat timer, static -> automatically initialised with 0 
    
    #if ENABLE_DBL_CLICK_FUNC
    static mask_t dc0 =~0, dc1 =~0, dc2 =~0, dc3 =~0, dc4 =~0, dc5 =~0;  	// negated 6 bit counter (doubleclick-timer)
    #endif
    mask_t new_val, diff;               // encoder variables
    //if (all_keys_mask == 0 ) return;    // no encoders -> nothing to do
    
    portENTER_CRITICAL_ISR(&EncBtn::timer_mux);
    in = EncBtn::read_in_regs();
    // encoder query code
    if ( all_enc_mask ) {   
        new_val = 0;        // new_val change from 0 to 3 (0, 1, 2, 3) or 3 to 0
        if ( in & all_enc_mask & enc_data[0].phase_a_mask ) new_val  = 3;
        if ( in & all_enc_mask & enc_data[0].phase_b_mask ) new_val ^= 1;   // convert gray to binary 
        diff = enc_data[0].last_val - new_val;
        if( diff & 1 ) {                 
            enc_data[0].last_val = new_val;            // store new as next last
            enc_data[0].enc_delta = enc_data[0].enc_delta + ((diff & 2) - 1);   // bit 1 = direction (+/-)
        }
    }   

    // key query code
    if ( ++ctInt == TIMER_TICK_KEY ) {   
        ctInt = 0;                      // Check the keys every 10 ms  
        in &= ~all_enc_mask;            // unmask encoder bits
        
        // debouncing keys (2-bit counter, reverse counting 3_>0)
        ct0 = ~(ct0 & in);				// reset or count ct0
        ct1 = ct0 ^ (ct1 & in);		    // reset or count ct1
        in &= ct0 & ct1;				// count until roll over
        // process keystate changes
        key_state ^= in;                            // then toggle debounced state
        rpt_flag ^= (rpt_flag & key_state & in);    // clear bits in rpt_flag if key_state changed
        key_press |= (key_state & in);				// key_state 0->1: key press detect
        key_release |= (~key_state & in);           // key_state 1->0: key release detect
        
        #if ENABLE_DBL_CLICK_FUNC
        key_dbl_clk |= (dctimer & key_state & in);  // set key_dbl_clk-bit if dctimer-bit is set and key repeatedly pressed
        // 5 bit (310ms) or 6 bit (630ms) dblclk counter
        dctimer |= (~dctimer & key_state & (~key_dbl_clk & dbl_clk_mask) & in);
        dc0 = ~(dc0 & dctimer);                     // reset or count dc0, dc1... etc
        dc1 = dc0 ^ (dc1 & dctimer);                        
        dc2 = (dc0 & dc1) ^ (dc2 & dctimer);
        dc3 = (dc0 & dc1 & dc2) ^ (dc3 & dctimer);
        dc4 = (dc0 & dc1 & dc2 & dc3) ^ (dc4 & dctimer);
        #if DBLCLK_SLOW    
        dc5 = (dc0 & dc1 & dc2 & dc3 &dc4) ^ (dc5 & dctimer);   // including this line changes the counter range from 31 ( 310 ms) to 63 (630 ms) 
        #endif
        dctimer &= (~(dc0 & dc1 & dc2 & dc3 & dc4 & dc5));    // dblclk-timer: reset or roll over if all bits are set
        #endif  // ENABLE_DBL_CLICK_FUNC

        if( (key_state & repeat_mask) == 0 )				    // check repeat mask: 
            rpt = (uint16_t)(REPEAT_START/TIMER_TICK_KEY);	        // start delay as long as key_state not set 
        if( --rpt == 0 )
        {
            rpt = (uint16_t)(REPEAT_NEXT/TIMER_TICK_KEY);		    // repeat delay
            key_rpt |= (key_state & repeat_mask);
            rpt_flag |= (key_state & repeat_mask);              // Prevents a short-press event from occurring when the key is released after a longPressedAndRepeat
        }
    }
    portEXIT_CRITICAL_ISR(&EncBtn::timer_mux);
}


//*********************************************************************************************

void EncBtn::begin() {
    if ( timer == NULL ) {
    #if ESP_IDF_VERSION_MAJOR >= 5      // arduino V3...
        timer = timerBegin(1000000);    // hardware timer every 1us
        timerAttachInterrupt(timer, &EncBtn::on_timer);
        timerAlarm(timer, TIMER_TICK * 1000, true, 0);   // timer interval (1 ms)
        delay(0);
    #else
        timer = timerBegin(0, 80, true);	// Divider 80 --> ESP32 clock is 80 MHz --> hardware timer every 1us
        timerAttachInterrupt(timer, &EncBtn::on_timer, false);
        timerAlarmWrite(timer, TIMER_TICK * 1000, true);	    // timer interval (1 ms)
        delay(0);
        timerAlarmEnable(timer);
    #endif
    }
}

void EncBtn::end() {
    timerEnd(timer);
    timer = NULL;
}

//******************************************************************************

Button::Button(int gpio, bool dblclk, bool repeat, bool active_high) {
    button = add_button(gpio, dblclk, repeat, active_high); 
    if ( button != 0 ) {
        gpio_nr = gpio;
        button_active_high = active_high;
    }
}

Button::~Button() {
    remove_button(button);
}


Encoder::Encoder(int gpio_A, int gpio_B, int steps, int16_t low, int16_t high, int16_t start, bool active_high) {
    int idx;
    phaseA_mask = add_button(gpio_A, false, false, active_high); 
    phaseB_mask = add_button(gpio_B, false, false, active_high); 

    enc_index = add_encoder(phaseA_mask, phaseB_mask);
        setLimits(low, high, start);
    enc_steps = steps;
}

Encoder::~Encoder() { 
    remove_button(phaseA_mask);
    remove_button(phaseB_mask);
    remove_encoder(enc_index); 
}

void Encoder::apply_limits() {
    if (enc_value < low_value_limit) enc_value = low_value_limit;
    if (enc_value > high_value_limit) enc_value = high_value_limit;
}

int16_t Encoder::readDelta() {
    return encode_read(enc_index, enc_steps);
}

bool Encoder::readValue() {
    int16_t delta;
    if ( (delta = readDelta()) == 0) 
        return false; 
    enc_value += delta;
    apply_limits();
    return true;
}

bool Encoder::readValue(int16_t &value) {
    bool rc = readValue();
    value = enc_value;
    return rc;
}

void Encoder::setValue(int16_t start) { 
    enc_value = start; apply_limits(); 
}  

void Encoder::setLimits(int16_t low, int16_t high, int16_t start) {
    if ( low > high ) {
        int16_t tmp = low;
        low = high;
        high = tmp;
    }
    low_value_limit = low;
    high_value_limit = high;
    enc_value = start;
    apply_limits();
}

#else
    #error This library only supports boards with ESP32!
#endif
