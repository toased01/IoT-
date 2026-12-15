/*  程式：Final_Client
 *  功能：期末客戶端的程式大架構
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

																								//Server的設定，根據你的狀態來修改
#define ServerIP    "192.168.199.6"  					//Server的IP
#define ServerPort  8090              					//Server的埠號
#define FlameDoPin 4
#define KY013_NTC_PIN 0
int counter = 0;
void setup(void) {//初始設定函數
	Serial.begin(9600);                 					//設定硬體UART的鮑率

	//這裡可以放你期末客戶端線路的硬體規劃
  
	//開始
  pinMode(FlameDoPin, INPUT);       //火焰偵測器Do接腳的D2為輸入接腳
  
	
	//結束

  //維持ESP8266初始化到連接上AP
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

  //顯示設定ESP8266單點連接
  for (counter = 0; counter < 5; counter) {
  	if (wifi.disableMUX()) {Serial.print("single ok\r\n"); break;} 
  }
  if (counter>=5) 				{Serial.print("single err\r\n");}
  Serial.print("\r\r\nESP8266's TCP/IP Configuration End.\r\n");
}

//資料結構宣告：伺服器和客戶端互傳的資料
//你可依據需求來變更欄位
typedef struct _ServerClientDS{
		int		ID;							//依據你們期末分組，最多有三人，可以以ID欄位來區分是誰發的訊號
													//例如：ID為1表示第一個客戶端、為2表示第二個客戶端
    int 	Sensor_Value;	//客戶端的第一個環境因子
    double   Temp;
    //當然可能還存在其他的設計方式，你們可以自由發揮
} ServerClientDS;

void loop(void) {
	//假設要每隔五秒鐘，才做一次環境因子的偵測
	//這一段就是用來實現這個概念
	static unsigned long	startTime = millis(); 									// 計時開始時間
  unsigned long 				currentTime = millis(); 								// 目前時間
  unsigned long 				elapsedTime = currentTime - startTime; 	// 經過的時間差

	if (elapsedTime < 5000) return; // 如果經過的時間差小於5000毫秒(5 秒)，不做任何事，直接跳脫loop()
	
	//過了五秒了，開始要做環境因子的偵測，再次之前，先顯示一下時間訊息，並重置計時開始時間
	Serial.println("Five seconds have passed!");
	startTime = currentTime; // 重置計時開始時間
	
  //這裡要寫你偵測第一個環境因子的程式
	//開始
   int     RawADC;                                 //分壓點的電壓數位值：0-->0V，1023-->5V

  RawADC = analogRead(KY013_NTC_PIN);             //讀進KY-013 NTC量測到溫度的數位值
  RawADC = 1023-RawADC;                           //做此修正是因為KY-013改版後，將NTC和10K歐姆的電阻換位

  //溫度計算流程流(網路上有非常多的程式可拿來用）
  //可能會很不精準，如需要精準資料，要想供貨廠商要資料手冊
  //其實，不用管溫度數據，也可以直接用RawADC來用，但一樣需要是情況來調整
  double Temp;
  Temp = log(((10240000/RawADC) - 10000));
  Temp = 1 / (0.001129148 + (0.000234125 + (0.0000000876741 * Temp * Temp ))* Temp );
  Temp = Temp - 273.15;                         //度K轉度C

	
  //結束，假如你第一個環境因子的數據是value1

  //這裡要寫你偵測第二個環境因子的程式
	//開始
	 int val     = digitalRead(FlameDoPin);  //讀取火焰偵測器Do接腳的狀態
   Serial.println(val); 
  //結束，假如你第一個環境因子的數據是value2

  //好，有了兩個環境因子了，又假如你是第一個客戶端
  //哪就可以來包裝你要傳遞的資料
	ServerClientDS	dataFromClient;

	dataFromClient.ID = 1;
	dataFromClient.Temp = Temp;	
	dataFromClient.Sensor_Value = val;	

	//資料包裝好了，那就傳給伺服器吧，其過程：建立連線、傳送、切斷連線
  if (!wifi.createTCP(ServerIP, ServerPort)){Serial.print("create tcp err\r\n");}	//建立連線失敗，那本次訊息就不傳送了，
  																																								//這樣就浪費5秒鐘，有其他種做法嗎？
  else                                      {Serial.print("create tcp ok\r\n");		//建立連線成功
    wifi.send((const uint8_t*) &dataFromClient, sizeof(ServerClientDS));					//傳送
    //因為不做echo，所以我砍了相關的程式碼
		
    wifi.releaseTCP();			//切斷連線，也不管有沒有成功切斷連線了
  }
  //因為每5秒才執行一次環境因子的偵測，所以要砍掉這個delay()，要不然會變成5+5＝10秒才做一次，那就洗洗睡吧！
}
     
