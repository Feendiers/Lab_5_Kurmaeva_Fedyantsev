#include <Arduino.h>
#include <WiFi.h>
#include <lwip/sockets.h>
#include <Adafruit_BMP280.h>
#include <SFE_BMP180.h>

// Перечислямый тип определения датчика
enum SensorType {BMP180 = 180, BMP280 = 280};

// Структура для передачи данных
#pragma pack(push, 1) 
typedef struct _SENSOR_DATA {  
  int Group; 
  char Name1[4]; 
  char Name2[4];
  SensorType Sensor; 
  double Pressure; 
  double Temperature; 
} SENSOR_DATA, *PSENSOR_DATA; 
#pragma pack(pop)

// Подключение к WiFi и ip-адресс сервера
char ssid[] = "";
char password[] = "";
char ip[] = "192.168.1.250";

// Порт
uint16_t port = 12345;

// Параметры соединения с сервером
struct sockaddr_in server_adr;
int sock;

// Объявление глобальной структуры для передачи данных
SENSOR_DATA Data {
  30301,
  {'F', 'E', 'D', 'Y'},
  {'K', 'U', 'R', 'M'},
  BMP280,   // Выбор типа датчика, вписать BMP180 или BMP280
  0.0,
  0.0
};

// Создание переменой для работы с датчиком
SFE_BMP180 bmp180;
Adafruit_BMP280 bmp280;

void setup() {
  // Инициазация программного порта
  Serial.begin(115200);
  Serial.println("Init serial");
  delay(500);

  // Проверка типа датчика

  // Для BMP180
  if (Data.Sensor == 180){
    bmp180.begin();
    Serial.println("BMP180 initialized");
  }

  // Для BMP280
  else if (Data.Sensor == 280){
    bmp280.begin(0x76);
    Serial.println("BMP280 initialized");
  }

  // Обработка ошибки проверки
  else {
    Serial.println("Mistake sensor initializtion");
    while (1); // Остановка программы при не корректном выборе
  }
  
  delay(1000);

  // Подключение к WiFi
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Try connected network...\n");
    delay(200);
  }
  
  // Вывод данных для подключения
  Serial.println("\nConnected to network");
  delay(10);

  Serial.printf("Device IP: %s\n", WiFi.localIP().toString());

  // Запись данных для запуска сервера
  server_adr.sin_family = AF_INET;
  server_adr.sin_port = htons(port);
  server_adr.sin_addr.s_addr = inet_addr(ip);

  // Запуск сервера
  sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0) {
      Serial.println("Socket ERROR");
      return;
  }
  Serial.println("Socket OK");

  // Подключение к серверу
  if (connect(sock, (struct sockaddr*)&server_adr, sizeof(server_adr)) < 0) {
      Serial.println("Connect ERROR");
      return;
  }
  Serial.println("Connected to server");
  
}

void loop() {
  delay(1000);

  char status;

  // Проверка типа датчика
  // Для 180
  if (Data.Sensor == 180){

    double temp, press;   // Переменные для записи

    // Начало работы датчика, получение данных для считывания температуры
    char check = bmp180.startTemperature();

    if (check > 0)
    {
      delay(check);
      bmp180.getTemperature(temp);    // Получение значения температуры
      
      // Получение данныз для считывания давления
      check = bmp180.startPressure(1);
      if (check > 0)
      {
        delay(check);
        bmp180.getPressure(press, temp);    // Получение значения давления
      }
    
    // Перевод в миллиметры ртутного столбца
    press = press * (760 * 100) / 101325;
   }

    // Отладочное сообщение
    //Serial.printf("Temp: %f\t Press: %f\n", temp, press);
    //delay(1000);

    // Запись данных в структуру
    Data.Temperature = temp;
    Data.Pressure = press;
  }

  // Для 280
  if (Data.Sensor == 280){

    // Считывание данных
    float T = bmp280.readTemperature();   
    float P = bmp280.readPressure();         

    // Перевод давления в миллиметры ртутного столбца
    P = P * 760 / 101325;

    // Отладочное сообщение
    //Serial.printf("Temp: %f, C | Press: %f, mmHg\n", T, P);
    //delay(1000);

    // Запись данных в структуру
    Data.Temperature = T;
    Data.Pressure = P;
  }

  // Отправка
  send(sock, (char*)&Data, sizeof(Data), 0);
  Serial.println("Data sent");

  // Приём ответа
  uint32_t response;
  int len = recv(sock, &response, sizeof(response), 0);

  if (len > 0 && response == 0xCAFECAFE) 
  {
    Serial.println("Server OK");
  } 
  else 
  {
    Serial.println("Wrong response");
  }
  
}