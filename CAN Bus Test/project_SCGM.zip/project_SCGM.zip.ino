#include <SPI.h>
#include <mcp2515.h>

MCP2515 mcp2515(53);   // UNO/Nano=10, Mega=53 로 바꿔
struct can_frame txMsg;
struct can_frame rxMsg;

const uint8_t LED_PIN = 13;  // 보드 LED로 동작 확인

// === 설정값 ===
#define CAN_SPEED   CAN_500KBPS     // 500 kbps
#define MCP_CLK     MCP_8MHZ        // 네 MCP2515 모듈 크리스탈에 맞춰 8/16MHz 선택!

unsigned long lastBeat = 0;
uint8_t ledState = 0;

void sendHeartbeat() {
  unsigned long now = millis();
  if (now - lastBeat >= 1000) {
    lastBeat = now;
    txMsg.can_id  = 0x200;
    txMsg.can_dlc = 2;
    txMsg.data[0] = 0x55;
    txMsg.data[1] = (uint8_t)((now / 1000) & 0xFF);
    mcp2515.sendMessage(&txMsg);
  }
}

void sendStateAck() {
  txMsg.can_id  = 0x201;      // 상태 응답 ID (원하면 바꿔)
  txMsg.can_dlc = 2;
  txMsg.data[0] = 0xA1;
  txMsg.data[1] = ledState;   // 1=ON, 0=OFF
  mcp2515.sendMessage(&txMsg);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin();
  mcp2515.reset();
  mcp2515.setBitrate(CAN_SPEED, MCP_CLK);
  mcp2515.setNormalMode();

  Serial.println("MCP2515 송수신 시작");
}

void loop() {
  // 1) 수신 처리
  if (mcp2515.readMessage(&rxMsg) == MCP2515::ERROR_OK) {
    // 명령: ID=0x101, 데이터 [0xA0, onoff, 0x00]
    if ((rxMsg.can_id == 0x101) && (rxMsg.can_dlc >= 2) && (rxMsg.data[0] == 0xA0)) {
      uint8_t onoff = rxMsg.data[1] ? 1 : 0;
      ledState = onoff;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);

      Serial.print("CMD A0 수신 → LED=");
      Serial.println(ledState ? "ON" : "OFF");

      sendStateAck(); // 처리 후 상태 응답
    }
  }

  // 2) 주기 하트비트 송신
  sendHeartbeat();
}
