/*  程式：Final_Server
 *  功能：期末伺服器端的程式大架構
 *  編輯：林文國
 *  編輯：林文國
 *  日期：2023/06/01
 *  說明：
 *        按我所想編碼，錯誤的可能性是有的，僅供你們參考
 */
//Arduino透過軟體的UART（使用RxPin和TxPin）和ESP826-ESP01通訊
#include <SoftwareSerial.h>           					//引入軟體UART的函數庫
const int RxPin = 3;                  					//軟體UART讀Rx接腳，連接到ESP8266的Tx接腳
const int TxPin = 2;                  					//軟體UART讀Tx接腳，連接到ESP8266的Rx接腳
SoftwareSerial mySerial(RxPin, TxPin);  				//創建一個軟體UART的物件

#include "ESP8266.h"                  					//引入ESP8266的函數庫
ESP8266 wifi(mySerial,9600);          					//建立ESP8266物件，其使用9600鮑率的軟體UART
                                      	
                                      		
#define SSID        "Toa"												//熱點的SSID，根據你的狀態來修改 
#define PASSWORD    "glgd7577"									//熱點的PASSWOR，根據你的狀態來修改 

#define SocketPort    8090            					//Socket的埠號
#define ServerTimeOut 10              					//允許客戶端連接的時間

#define beeper 7

#include <LiquidCrystal.h>    // 引用 LiquidCrystal Library
const int RS_Pin = 8;
const int En_Pin = 9;
const int D4_Pin = 10;
const int D5_Pin = 11;
const int D6_Pin = 12;
const int D7_Pin = 13;                           
LiquidCrystal lcd(RS_Pin, En_Pin, D4_Pin, D5_Pin, D6_Pin, D7_Pin);//建立LiquidCrystal的物件lcd

#define fanPWMPin       6                         //D6接腳：PWM控制波形的輸出接腳
#define fanSensorPin    5                         //D5接腳：讀取速度數據的輸入接腳
#define fanPoles        4                         //風扇馬達極數   

int           Speed = 0;
int           RawADC;                             //分壓點的電壓數位值：0-->0V，1023-->5V                          
unsigned long SensorPulsTijd;                     //TACH信號的半周期時間
double        frequency;                          //TACH信號的頻率
double        fanSpped;                           //馬達轉速，單位rpm (Revolution(s) Per Minute，每分鐘轉速)

void fanspeed(int fire ,double temp);
void printtemp(double temp);
void firewarning(int fire);

int counter = 0;

void setup(void) {//初始設定函數
	Serial.begin(9600);                 					//設定硬體UART的鮑率
	//這裡可以放你期末伺服器線路的硬體規劃
	//開始
	lcd.begin(16, 2);
  pinMode(beeper,OUTPUT);
  pinMode(fanSensorPin, INPUT);                  //設定讀取速度數據的接腳為輸入接腳
  pinMode(fanPWMPin, OUTPUT);                     //設定PWM控制波形的接腳為輸出接腳
  digitalWrite(fanSensorPin,HIGH);                //因為要量測波形LOW的時間，故先將接腳設定為HIGH
	//結束

	//維持ESP8266初始化到連接上AP並建立一個伺服器
  //開始設定ESP8266..
  Serial.print("\r\r\nSetup ESP8266 Begin...\r\n");    					//顯示初始化開始的訊息
  
  //A. 確認Arduino有無連接到ESP8266-ESP01
  Serial.print("   Is  ESP8266    available --> ");
  while (counter < 5) {
  	if (wifi.kick()) break;	//下達AT指令：回傳直為真表示成功加入；反之，無法加入
  	counter++;
  }
  if (counter >= 5) {														//下達AT指令
  	Serial.println("NO!");											//ESP8266無回應，檢查系統
  	Serial.println("Check Your System and then try again\r\n");
  	while (1);																					//進入無窮迴圈
  }
  Serial.print("Yes!\r\r\n");										//ESP8266有回應，可繼續執行

  //B. 將ESP8266模組設定為站點模式
  Serial.print("   Set ESP8266 as a Station --> ");
  counter = 0;
  while (counter < 5) {
  	if (wifi.setOprToStation()) break;	//下達將ESP8266設定為station的指令：回傳直為真表示成功加入；反之，無法加入
  	counter++;
  }
  if (counter >= 5) {
  	Serial.println("Failed!");										//無法將ESP8266設定唯一個站點
  	Serial.println("Check Your System and then try again\r\n");
  	while (1);																					//進入無窮迴圈
  }
  Serial.println("DONE!");										//成功將ESP8266設定唯一個站點

  //C. 加入一個WiFi熱點
  Serial.print("   Let ESP8266 join a  AP   --> ");
  counter = 0;
  while (counter < 5) {
  	if (wifi.joinAP(SSID, PASSWORD)) break;	//下達讓ESP8266加入AP的指令：回傳直為真表示成功加入；反之，無法加入	
  	counter++;
  }
  if (counter >= 5) {
  	Serial.println("Failed!");										//無法將ESP8266設定唯一個站點
  	Serial.println("Check Your System and then try again\r\n");
  	while (1);																					//進入無窮迴圈
  }
  Serial.println("DONE!");										//成功將ESP8266設定唯一個站點
  Serial.println("Setup ESP8266 End\r\n");  				//結束初始設定

   //開始進行TCP/IP的設定
  Serial.println("\r\r\nESP8266's TCP/IP Configuration Begin...\r\n");
  Serial.print("ESP8266's IP:\r\n");   							//	列印AP配置給 ESP8266的IP
  Serial.println(wifi.getLocalIP().c_str());				//		對ESP8266下達詢問IP的指令並列印回應

  //顯示設定ESP8266可接受多點連接的結果
  for (counter = 0; counter < 5; counter) {
  	if (wifi.enableMUX()) {Serial.print("multiple ok\r\n"); break;} 
  }
  if (counter>=5) 				{Serial.print("multiple err\r\n");}

  //顯示驅動ESP8266開設一個TCP Socket Server的結果
  for (counter = 0; counter < 5; counter) {
  	if (wifi.startTCPServer(SocketPort)) {Serial.print("start tcp server ok\r\n"); break;}
  } 
	if (counter>=5)	{
		Serial.print("start tcp server err\r\n");
		Serial.println("Check Your System and then try again\r\n");
  	while (1);																					//進入無窮迴圈
  }

	Serial.print("\r\r\nESP8266's TCP/IP Configuration End.\r\n");
}

//資料結構宣告：伺服器和客戶端互傳的資料
//你可依據需求來變更欄位
typedef struct _ServerClientDS{
		int		ID;							//依據你們期末分組，最多有三人，可以以ID欄位來區分是誰發的訊號
													//例如：ID為1表示第一個客戶端、為2表示第二個客戶端
    int 	Sensor_Value;	//客戶端的第一個環境因子
    double Temp;	//客戶端的第二個環境因子
    //當然可能還存在其他的設計方式，你們可以自由發揮
} ServerClientDS;

//伺服器永遠在收資料，並根據那個客戶端、那個環境因子來做反應
void loop(void) {//100ms的週期函數：如有收到來自客戶端的訊息，Echo回去
  ServerClientDS	dataFromClient;
  uint8_t mux_id;

  //接收資料
  uint32_t len = wifi.recv(&mux_id, (uint8_t*) &dataFromClient, sizeof(ServerClientDS), 100);
  if (len > 0) {//大於0，表示有收到資料，伺服器要做反應了，很多解釋API的程式碼我砍掉了
    
    //顯示所收到的訊息
    Serial.print("Received from Client ID：");    Serial.println(dataFromClient.ID);							//印出ID
    Serial.print("Sensor1's Value  : ");					Serial.println(dataFromClient.Sensor_Value);	//印出第一環境因子
    Serial.print("Sensor1's Value  : ");					Serial.println(dataFromClient.Temp);//印出第二環境因子
		Serial.print("\r\r\n");

		if (dataFromClient.ID==1) {
    
		  //資料來自第一個客戶端，你伺服器要如何反應他的兩個環境因子
      fanspeed(dataFromClient.Sensor_Value ,dataFromClient.Temp);
      printtemp(dataFromClient.Temp);
      firewarning(dataFromClient.Sensor_Value);
      
		}
   

	delay(100);	//這個delay還是需要有的，要不然esp8266會比較忙碌
}
}
void fanspeed(int fire ,double temp){
  if(fire==HIGH){analogWrite(fanPWMPin,255);}
  else if(temp>=30){analogWrite(fanPWMPin,180);}
  else if(temp>=25){analogWrite(fanPWMPin,120);}
  else {analogWrite(fanPWMPin,60);}
  
  SensorPulsTijd  = pulseIn(fanSensorPin, LOW);   //讀取TACH信號半周期的時間(us)
  frequency       = 1000000/(SensorPulsTijd*2);   //計算TACH信號的頻率
  fanSpped        = 120*frequency/fanPoles;       //計算馬達轉速

  //輸出相關數據
  Serial.print("\r\n\n Next Fan parameters:");
  Serial.print("=================================\r\n");
  Serial.print("Fan Speed Control Coomand = "); Serial.println(Speed);          //以PWM工作週期為轉速命令
  Serial.print("Fan PWM Duty Cycle in %   = "); Serial.println(Speed/2.55,2);   //印出PWM工作週期
  Serial.print("Fan Rotated in microsec.  = "); Serial.println(SensorPulsTijd); //馬達電氣轉速，單位：us
  Serial.print("Fan Rotated in Herz       = "); Serial.println(frequency);      //馬達電氣轉速，單位：HZ
  Serial.print("Fan Rotated in RPM        = "); Serial.println(fanSpped);       //馬達機械轉速，單位：RPM
  Serial.print("\r\n");
  
  delay(100);                                    //每三秒進行一次，三秒是為方便觀察命令的變化
}
void printtemp(double temp){
  lcd.setCursor(0,0);
  lcd.print(" Temp:");
  lcd.print(temp,1);
  lcd.print(" deg.C  ");        
}
void firewarning(int fire){
  lcd.setCursor(0,1);
  if(fire==HIGH){
  lcd.print("  Fire Warning!");
  digitalWrite(beeper,HIGH);
  delay(300);
  digitalWrite(beeper,LOW);
  lcd.setCursor(0,1);
  lcd.print("                ");
  }
  }
