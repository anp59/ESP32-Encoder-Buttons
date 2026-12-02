/*  This example provides a brief overview of the library's capabilities. 
    It uses two buttons and an encoder with a button. 
    The output is displayed in the serial monitor. 
 */

#include <Arduino.h>
#include "Encoder_Buttons.h"

#if CONFIG_IDF_TARGET_ESP32C3
#define BTN1 10
#define BTN2 4
#define ENC_A 0
#define ENC_B 3
#define ENC_BTN 8
#endif

#if CONFIG_IDF_TARGET_ESP32
#define BTN1 25
#define BTN2 26
#define ENC_A 13
#define ENC_B 14
#define ENC_BTN 16
#endif

#if CONFIG_IDF_TARGET_ESP32S3
#define BTN1 3
#define BTN2 4
#define ENC_A 41
#define ENC_B 42
#define ENC_BTN 8
#endif


/* 
 * A pushbutton can be used to distinguish between three states:
 * First, a short click, a double click, and a long click; second, a click with repeat; and third, a long click with repeat. 
 * Two pushbuttons and one pushbutton on the encoder result in 2x (2x3) distinguishable states.
 * Using the pushbutton group (1 evaluable state) and the encoder button adds 2 more.
 * This means a total of 14 distinguishable states. 
*/

// Button(int gpio, bool dblclk = false, bool long_repeat = false, bool active_high = ACTIVE_LOW)
Button btn1(BTN1, true, true, ACTIVE_LOW);     // Connect the pushbutton between Vcc (3.3V) and GPIO
Button btn2(BTN2, true, true, ACTIVE_LOW);     // Connect the pushbutton between Gnd and GPIO
Button enc_btn(ENC_BTN, false, true, ACTIVE_LOW);
// ButtonGroup(const Button &ib1, const Button &ib2)
ButtonGroup bg1(btn1, btn2);

// Encoder(int gpio_A, int gpio_B, int steps, int16_t low = 0, int16_t high = 10, int16_t start = 0, bool active_high = ACTIVE_LOW)
// lowest value -100, highest value 100, start value 5
Encoder encoder(ENC_A, ENC_B, 4, -100, 100, 5);  // encoder steps: KY-040 = 4, *ALPS = 2

/**************************************************/

void setup() {
    Serial.begin(115200);
	while(!Serial) {
		yield();
	}
	// static class function
    EncBtn::begin();	// init interrupt routine. EncBtn::end() stops the interrupt, for example, in the case of time-critical tasks

    Serial.println("\nEncoder-Button Demo\n");
}
 
void loop() {
    static int count= 0;
    short int encoderValue = 0;
    

    // #########################  bg1 ################################################
    if (bg1.pressed()) {
        Serial.println("btn1 and btn2 were pressed at the same time");
    } 

    // ##########################  btn1  ###############################################
     if (btn1.longPressed() && enc_btn.state()) {
        Serial.println("btn1 long pressed + enc_btn press");
    }   
    if (btn1.shortPressed()) {
        Serial.println("btn1 short pressed");
    }
    if (btn1.doublePressed()) {
        Serial.println("btn1 double pressed");
    }


    // #######################  btn2  ##########################################
    if (btn2.longPressedAndRepeat()) {
        Serial.printf("btn2 long pressedAndRepeat %d\n", count++);
    }
    // if (btn2.pressedAndRepeat()) {
    //     Serial.printf("btn2 pressedAndRepeat %d\n", count++);
    // }
    if (btn2.shortPressed()) {
        Serial.println("btn2 short pressed");
    }
    if (btn2.doublePressed()) {
        Serial.println("btn2 double pressed");
    }
    
// ######################## enc_btn #####################################
    if (enc_btn.longPressed()) {        // Does not work when a “pressed” query is active
        Serial.println("enc_btn long_pressed");
    }

    if (enc_btn.released()) {
        Serial.println("enc_btn released");
    }
    if (enc_btn.pressed() ) {
        Serial.println("enc_btn pressed");
    }

// ######################## encoder ######################################
    if (encoder.readValue(encoderValue))
        Serial.println(encoderValue);
 
    vTaskDelay(5);
}


