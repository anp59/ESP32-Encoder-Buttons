### (Noch) eine Arduino/ESP32 Bibliothek zur Abfrage von Tasten und Drehencodern, welche die Familie der ESP32 MCU's unterstützt.

Die Programmlogik basiert auf einer Idee von Peter Dannegger (https://www.mikrocontroller.net/articles/Entprellung#Debounce-Makro_von_Peter_Dannegger). 
Die Tasten- und Encoderabfrage inklusive das Entprellen der Eingänge erfolgt Interrupt-gesteuert, 
die Auswertung kann über Funktionsaufrufe an beliebigen Stellen des Programms erfolgen.  
Es können maximal 32 Eingabe-GPIO für Tasten und/oder Drehencoder definiert werden, jeweils wahlweise als active-low oder active-high.
Bei den Tasten lassen sich die Ereignisse press, release, short_press, long_press, long_press and repeat, press and repeat sowie double click unterscheiden.
Zwei Tasten können darüberhinaus zu einer Gruppe zusammengefasst werden, um eine gleichzeitige Betätigung auszuwerten.
Für Encoder lassen sich der Wertebereich und der Startwert festlegen. Es werden 1-, 2-, oder 4-step-Encoder unterstützt. 
<br>
<br>
### (Yet another) Arduino/ESP32 library for reading buttons and rotary encoders, which supports the ESP32 MCU family.

The program logic is based on an idea by Peter Dannegger (https://www.mikrocontroller.net/articles/Entprellung#Debounce-Makro_von_Peter_Dannegger).
Button and encoder polling, including debouncing of the inputs, is interrupt-driven;
the results can be evaluated via function calls at any point in the program.  
A maximum of 32 input GPIOs can be defined for buttons and/or rotary encoders, each configurable as either active-low or active-high.
The runtime of the polling routine (interrupt routine) is independent of the number of defined buttons and encoders. 
For buttons, the following events can be distinguished: press, release, short_press, long_press, long_press and repeat, press and repeat, and double click.
Furthermore, two buttons can be grouped together to detect simultaneous activation.
For encoders, the value range and the starting value can be specified. 1-, 2-, or 4-step encoders are supported.





