// GxEPD2_HelloWorld.ino by Jean-Marc Zingg

// see GxEPD2_wiring_examples.h for wiring suggestions and examples
// if you use a different wiring, you need to adapt the constructor parameters!

// uncomment next line to use class GFX of library GFX_Root instead of Adafruit_GFX
//#include <GFX.h>
#include "esp_heap_caps.h"

#define ENABLE_GxEPD2_GFX 0

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
// #include <Fonts/FreeSerifBoldItalic35pt7b.h>
#include <Fonts/cmr1035pt7b.h>

#include <U8g2_for_Adafruit_GFX.h>
#include <u8g2_fonts.h>

// select the display class and display driver class in the following file (new style):
#include "GxEPD2_display_selection_new_style.h"

// or select the display constructor line in one of the following files (old style):
#include "GxEPD2_display_selection.h"
#include "GxEPD2_display_selection_added.h"

// alternately you can copy the constructor from GxEPD2_display_selection.h or GxEPD2_display_selection_added.h to here
// e.g. for Wemos D1 mini:
//GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(/*CS=D8*/ SS, /*DC=D3*/ 0, /*RST=D4*/ 2, /*BUSY=D2*/ 4)); // GDEH0154D67

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

// GDEM0213B74 128x250, SSD1680

// another serial for T5 lilygo 
#define TXD2 19  //GPIO19  - TX
#define RXD2 14 //GPIO14  - Rx

#define MAX_SHFT 40
RTC_DATA_ATTR uint32_t cnt=0; // loop id
RTC_DATA_ATTR float p_tin; 
RTC_DATA_ATTR float p_tout; 

// -------------------------- Termometr -----------------------------
#define OneWirePIN 13
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(OneWirePIN);             // signal
DallasTemperature sensors(&oneWire);//termometer
DeviceAddress thermometer[2];
int devicecount;

// -------------------------- Setting WEB client -----------------------------

#include <WiFi.h>
#include <WiFiMulti.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

WiFiMulti wifiMulti;

const char* ssid     = "a1";
const char* password = "*urdnme!";


// -------------------------- Sleep conf -----------------------------

// used by deep sleep API
#define uS_TO_S_FACTOR 1000000  /* Conversion factor for micro seconds to seconds */
#define TIME_TO_SLEEP  10      /* Time ESP32 will go to sleep (in seconds) */

//  -------------------------- End -----------------------------

void setup()
{
  int devicecount;
  int i;
  float tin, tout;
  char TmpOut[8], TmpIn[8];
  
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);
  Serial.print("### Start program version ###\n");
  Serial.printf(" Loop iteration nr %d \n", cnt);
  Serial.printf(" Heap stat %d \n", heap_caps_get_free_size(0xffffffff));
  
  wifiMulti.addAP("a1", "*urdnme!");
  while ((wifiMulti.run() != WL_CONNECTED)) {
    Serial.print(".");
  }
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  // init display
   display.init(115200, cnt==0 );
   display.setTextColor(GxEPD_BLACK);
   display.firstPage();
   display.setRotation(1);  // 0==portrait
   display.setFont(&cmr1035pt7b);
   if ( cnt == 0 ) showTempHeader(0);

   
  // get number of thermometers
  sensors.begin();
  devicecount = sensors.getDeviceCount();
  Serial.printf("We have %d devices connected\n", sensors.getDeviceCount());
  if (devicecount==0) { showError("No Temp dev", 1); display.setFont(&cmr1035pt7b); }
  if (devicecount==1) { tout=0.0; }
  for (i=0; i< devicecount; i++)
   {
   if (!sensors.getAddress(thermometer[i], i))
     Serial.printf("error can't obtain thermometer 0 address\n");
     break;
    sensors.setResolution(thermometer[i], 12);
   }
  sensors.requestTemperatures();
  for(i=0; i< devicecount; i++)
   Serial.printf("Temperature id(%d) == %f \n", i, sensors.getTempCByIndex(i)); 
  tin=round(sensors.getTempCByIndex(0) * 10) /10; 
  if (devicecount==2) tout=round(sensors.getTempCByIndex(1) * 10) /10;;  // read if there are two devices otherwise display 0.0
  // Serial.printf(" -- temps in %f, %f out %f %f\n",tin, tout, p_tin,p_tout);
  
  if ( cnt==0 ) // 1st time
    {
      p_tin=tin; p_tout=tout;
    }
  else
    {
      if ((abs(p_tin - tin))> 0.1  || (abs(p_tout - tout) > 0.1) ) 
        {
         // Serial.printf(" --- temps modified\n");
         p_tin = tin;
         p_tout = tout;
         
         sprintf(TmpOut,"%.1f",tout);
         sprintf(TmpIn,"%.1f",tin);
         showTempChanges(TmpIn,TmpOut,cnt%MAX_SHFT );
         thingspeakcall(TmpIn,TmpOut);
        }
    }
  cnt++;
  display.hibernate();
   Serial.printf(" Going sleep \n Bye \n");
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
 
}


void showTempHeader( int swp)
 {
  int16_t shf_x = 0 , shf_y= 0;
 
  // -------------------------------
  // swap color mgt

  uint16_t  white = swp==0 ? GxEPD_WHITE : GxEPD_BLACK ;
  uint16_t  black = swp==0 ? GxEPD_BLACK : GxEPD_WHITE ;

  Serial.printf("Start of showTemp function\n");
  do
  {
   display.fillScreen(GxEPD_WHITE);
   display.setTextColor(black);
   display.setCursor(200-shf_x,55+shf_y); //x,y
   display.print("C");
// Celscjusz sign
   display.drawCircle(200, 12, 6, GxEPD_BLACK);
   display.drawCircle(200, 12, 4, GxEPD_BLACK);
   display.drawLine(10,64,200,64,GxEPD_BLACK );
  }
  while (display.nextPage());
 }

 
void showError(String str, int loop)
 {
  char Out[10];
  sprintf(Out,"E: %s 1",str);
  do
  {
   display.fillScreen(GxEPD_WHITE);
   display.setTextColor(GxEPD_BLACK);
   display.setFont(&FreeMonoBold12pt7b);
   display.setCursor(10,50);
   display.print(Out);
  }
  while (display.nextPage());
  while(loop)
    delay(3000);
 }
 
 //  ------------------------- managing TEMP on display ------------------------- 
void toDisp(char* val, int ofsx, int ofsy)
 {
  int16_t x, y;
  uint16_t w,h;
  int dystr=6+2;

  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);
    display.getTextBounds(val, 1, 1, &x, &y, &w, &h);
    display.setCursor(x + ofsx, (-1)*y+dystr+ofsy);
    // Serial.printf("1st string %d,%d, %d, %d \n",x,y,w,h);
    display.print(val);
   }
  while (display.nextPage());
  Serial.printf("Partial update done\n");
 }
 
void showTempChanges(char* TmpIn, char* TmpOut, int sft)
 {
   // upper part
  display.setPartialWindow(0, 0, 190, 63);
  toDisp(TmpOut,0+sft,0);
// lower part
  display.setPartialWindow(30, 72, 210, 62);
  toDisp(TmpIn,40+sft,66);
  display.hibernate();
 }

 void thingspeakcall(String TmpIn, String TmpOut)
 {
   Serial.printf("temp: %s - %s\n", TmpIn.c_str(), TmpOut.c_str());

// making Thingspeak url
  String url="https://api.thingspeak.com/update?api_key=SUVLFNOF3EHBSJDN";
  // String url="https://web.test.pl:4443/iiidex.html";
  // String url="https://192.168.1.48:8000/update?api_key=SUVLFNOF3EHBSJDN";
  url+="&field1=";  url+=TmpIn.c_str();
  url+="&field2=";  url+=TmpOut.c_str();
  Serial.printf("Generated URL %s \n",url.c_str());

 // reconnect to Wifi just in case disconnect happened
  while(wifiMulti.run() != WL_CONNECTED) {
     Serial.println("WiFi not connected!");
     delay(1000);
   }

 // manage hhtp connection
   HTTPClient https;
   if (https.begin( url)) 
     {  // HTTPS
        // start connection and send HTTP header
        https.setReuse(false);
        // Serial.printf("Shortly before GET\n");
        int httpCode = https.GET();
        Serial.printf("Just come back from GET with result %d\n",httpCode);
        // httpCode will be negative on error
        if (httpCode > 0) 
        {
            // HTTP header has been send and Server response header has been handled
                Serial.printf("[HTTPS] GET... code: %d\n", httpCode);
            // file found at server
                if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) 
                  {
                    String payload = https.getString();
                    Serial.println(payload);
                  } 
                else 
                {
                  Serial.printf("[HTTPS] GET... failed, error: %s\n", https.errorToString(httpCode).c_str());
                }
         } //httpCode > 0
    else
      Serial.printf("[HTTPS] GET... failed, error: %s\n", https.errorToString(httpCode).c_str());
  https.end();
     }
  delay(60000);
 }
//  ------------------------- managing TEMP on display END ------------------------- 

void loop() {
  
  Serial.printf("Start Loop \n");
  
  delay(3000);
      Serial.printf("By end of function\n");
  };
