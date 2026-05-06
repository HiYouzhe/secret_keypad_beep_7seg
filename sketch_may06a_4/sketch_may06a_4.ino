// --- 腳位設定 ---
const int beepPin = 26;                      // 蜂鳴器接 Pin 26
const int digitPins[] = {22, 23, 24, 25};    // 七段顯示器 COM1~COM4
const int segmentPins[] = {30, 31, 32, 33, 34, 35, 36, 37}; // 七段顯示器 a~dp

// 鍵盤腳位
const int colPins[] = {38, 39, 40, 41};      // C1, C2, C3, C4
const int rowPins[] = {42, 43, 44, 45};      // R1, R2, R3, R4

// 共陽極字形編碼 (0-9)，0xFF 為全滅
const byte numTable[] = {
  0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90, 0xFF
};

// 您的 Keymap 排列
char keyMap[4][4] = {
  {'0','1','2','3'}, 
  {'4','5','6','7'},
  {'8','9','A','B'},
  {'C','D','E','F'}  // E為設定鍵，F為倒退鍵
};

// --- 系統變數 ---
String currentPassword = "1234"; // 初始密碼
String inputBuffer = "";
int displayDigits[4] = {10, 10, 10, 10};

char lastKeyDetected = '\0';
unsigned long ePressStartTime = 0;
bool eIsHolding = false;
bool isSettingMode = false;

void setup() {
  pinMode(beepPin, OUTPUT);
  digitalWrite(beepPin, LOW); 

  for (int i = 0; i < 4; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], HIGH); 
  }
  for (int i = 0; i < 8; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], HIGH);
  }
  for (int i = 0; i < 4; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], HIGH);
    pinMode(colPins[i], INPUT_PULLUP);
  }
}

void loop() {
  char currentKey = scanKeypad();
  handleLogic(currentKey);
  refreshDisplay();
}

char scanKeypad() {
  char key = '\0';
  for (int r = 0; r < 4; r++) {
    digitalWrite(rowPins[r], LOW);
    for (int c = 0; c < 4; c++) {
      if (digitalRead(colPins[c]) == LOW) {
        delay(5);
        if (digitalRead(colPins[c]) == LOW) key = keyMap[r][c];
      }
    }
    digitalWrite(rowPins[r], HIGH);
  }
  return key;
}

void handleLogic(char key) {
  // --- 長按 E 鍵：進入設定模式 ---
  if (key == 'E') {
    if (!eIsHolding) {
      ePressStartTime = millis();
      eIsHolding = true;
    } else if (millis() - ePressStartTime >= 2000) {
      isSettingMode = true;
      inputBuffer = "";
      updateBuffer();
      eIsHolding = false;
    }
  } else {
    eIsHolding = false;
  }

  // --- 按下 F 鍵：倒退鍵功能 ---
  if (key == 'F' && key != lastKeyDetected) {
    if (inputBuffer.length() > 0) {
      inputBuffer.remove(inputBuffer.length() - 1); // 刪除最後一個字元
      updateBuffer();
    }
  }

  // --- 按下 0-9：數字輸入 ---
  if (key >= '0' && key <= '9') {
    if (key != lastKeyDetected) {
      inputBuffer += key;
      updateBuffer();

      if (inputBuffer.length() == 4) {
        if (isSettingMode) {
          currentPassword = inputBuffer;
          blinkEffect(2, false); 
          isSettingMode = false;
        } else {
          if (inputBuffer == currentPassword) {
            blinkEffect(3, false); 
          } else {
            triggerErrorAction(); // 閃1下 + 叫1下
          }
        }
        inputBuffer = ""; 
        updateBuffer();
      }
    }
  }
  lastKeyDetected = key;
}

void updateBuffer() {
  for (int i = 0; i < 4; i++) {
    if (i < inputBuffer.length()) {
      displayDigits[i] = inputBuffer[i] - '0';
    } else {
      displayDigits[i] = 10; // 不足四位數的地方顯示全滅
    }
  }
}

void refreshDisplay() {
  for (int i = 0; i < 4; i++) {
    for(int d=0; d<4; d++) digitalWrite(digitPins[d], HIGH);
    byte pattern = numTable[displayDigits[i]];
    for (int s = 0; s < 8; s++) {
      digitalWrite(segmentPins[s], (pattern >> s) & 0x01);
    }
    digitalWrite(digitPins[i], LOW); 
    delay(4); 
  }
}

void triggerErrorAction() {
  digitalWrite(beepPin, HIGH); 
  unsigned long start = millis();
  while (millis() - start < 200) {
    for(int d=0; d<4; d++) digitalWrite(digitPins[d], HIGH);
  }
  digitalWrite(beepPin, LOW); 
  start = millis();
  while (millis() - start < 200) {
    refreshDisplay();
  }
}

void blinkEffect(int times, bool sound) {
  for (int i = 0; i < times; i++) {
    if(sound) digitalWrite(beepPin, HIGH);
    unsigned long start = millis();
    while (millis() - start < 200) {
      for(int d=0; d<4; d++) digitalWrite(digitPins[d], HIGH);
    }
    if(sound) digitalWrite(beepPin, LOW);
    start = millis();
    while (millis() - start < 200) {
      refreshDisplay();
    }
  }
}
