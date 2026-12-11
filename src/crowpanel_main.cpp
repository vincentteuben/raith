#include <Arduino.h>
#include "crowpanel.h"
void setup(){
    Serial.begin(115200);
    delay(300);
    Serial.println("ATUM / RAITH / CrowPanel | Hello World");
}
void loop(){
    static bool started=false;
    if(!started){
        started=true;
        if(!raith::run_crowpanel(frame))Serial.println("RAITH CrowPanel | FAIL");
    }
    delay(1000);
}
