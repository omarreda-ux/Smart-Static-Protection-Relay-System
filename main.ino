#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <MFRC522.h>
#include <DHT11.h>
#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <PZEM004Tv30.h>

#define A1 27
#define A2 26
#define A3 36
#define A4 34
#define A5 35

#define B1 170
#define B2 250
#define B3 0.2
#define B4 3000

const char* X1="Redmi Note 11";
const char* X2="1234567890";

WebServer S(80);
Preferences P;

MFRC522 R(5,15);
MFRC522::MIFARE_Key K;

byte U1[4]={0x73,0x65,0x27,0xD3};
byte U2[4]={0xB3,0x47,0xC9,0x2A};

DHT11 D(4);
LiquidCrystal_I2C L(0x27,20,4);
PZEM004Tv30 Z(Serial2,33,32);

float v,i,p,e,f,pf,t,h;
int ov,uv,fp=0,c=1;
float oc,hp;

char m='A',k0='A',k;

Keypad KPD=Keypad(makeKeymap((char[4][4]){{'1','2','3','A'},{'4','5','6','B'},{'7','8','9','C'},{'F','0','#','D'}}),
(byte[4]){12,13,16,17},(byte[4]){2,0,25,14},4,4);

String F1(float x){return x<uv?"U":x>ov?"O":"N";}
String F2(float x){return x>oc?"O":"N";}

void H0(){
String s=R"rawliteral(<html><body>OK</body></html>)rawliteral";
S.send(200,"text/html",s);
}

void H1(){
String j="{\"v\":"+String(v)+",\"i\":"+String(i)+"}";
S.send(200,"application/json",j);
}

void setup(){
P.begin("x",0);
ov=P.getInt("o",0); if(!ov)ov=B2;
uv=P.getInt("u",0); if(!uv)uv=B1;
oc=P.getFloat("c",0); if(!oc)oc=B3;
hp=P.getFloat("p",0); if(!hp)hp=B4;

Serial.begin(115200);
WiFi.begin(X1,X2);
while(WiFi.status()!=WL_CONNECTED){delay(200);}

S.on("/",H0);
S.on("/data",H1);
S.on("/r",HTTP_POST,[](){c=1;S.send(200,"t","1");});
S.begin();

Wire.begin(21,22);
L.init(); L.backlight();

SPI.begin(); R.PCD_Init();

pinMode(A1,1);
pinMode(A2,1);
pinMode(A4,0);
pinMode(A5,0);
pinMode(A3,0);
}

void loop(){

v=Z.voltage(); if(isnan(v)||v>300)v=0;
i=Z.current();
p=Z.power(); if(v==0)p=0;
e=Z.energy();
f=Z.frequency(); if(v==0)f=0;
pf=Z.pf(); if(v==0)pf=0;

while(analogRead(A3)>4000){
digitalWrite(A1,0);
v=Z.voltage(); i=0;p=0;e=0;f=0;pf=0;
int tt,hh; D.readTemperatureHumidity(tt,hh);
t=tt; h=hh;
S.handleClient();
}

int s=0;
for(int x=0;x<50;x++) s+=analogRead(A4);
s/=50;

if(s<300){digitalWrite(A2,0);fp=1;}
else if(s>600){digitalWrite(A2,1);fp=0;}

int fz=analogRead(A5);
if(fz<2000){
digitalWrite(A1,0);
while(1){
fz=analogRead(A5);
if(fz>2000){
if(R.PICC_IsNewCardPresent()&&R.PICC_ReadCardSerial()){
if(memcmp(R.uid.uidByte,U1,4)==0){
digitalWrite(A1,1);
break;
}
}
}
}
}

k=KPD.getKey();
if(k){
if(k=='A'||k=='B'||k=='C'||k=='D'||k=='#'){
m=k;
if(m!=k0){k0=m;L.clear();}
}
}

while(c==0){
S.handleClient();
if(KPD.getKey()=='F'){c=1;break;}
}

if(c&&v>uv&&v<ov) digitalWrite(A1,1);

if(v>ov||v<uv) digitalWrite(A1,0);

if(i>oc){c=0; digitalWrite(A1,0);}
else if(v>uv&&v<ov) digitalWrite(A1,1);

S.handleClient();
}
