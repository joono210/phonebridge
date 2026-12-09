// 아이폰(HM-10) → Pro Micro → PC 키보드 입력 : 한글/영어 자동 전환 버전
//
// ※ 필요한 라이브러리: "HID-Project" (by NicoHood)
//    Arduino IDE → 라이브러리 매니저에서 "HID-Project" 검색 → 설치
//
// 원리
//  1) 받은 UTF-8 한글을 초성/중성/종성으로 분해 → 두벌식 키로 입력 (한 = g k s)
//  2) 한글이 나오면 [한/영] 키를 눌러 한글 모드로, 영문 알파벳이 나오면 다시 영문 모드로
//  3) 메시지가 끝나면(잠시 입력이 없으면) 항상 영문 모드로 되돌려 놓는다
//
// ★ 규칙: PC는 평소에 "영문 모드"로 두세요. (장치가 영문 상태라고 가정하고 동작합니다)

#include <HID-Project.h>

// 함수 미리 선언
void setHangulMode(bool on);
void typeKeys(const char* s);
void typeAscii(uint8_t c);
bool isAsciiLetter(uint32_t cp);
void handleCodepoint(uint32_t cp);
void feedByte(uint8_t b);

const unsigned long BAUD = 9600;          // HM-10 기본 속도
const uint8_t  KEY_DELAY_MS    = 3;       // 키 사이 간격 (글자가 빠지면 늘리기)
const uint8_t  TOGGLE_DELAY_MS = 40;      // 한/영 전환 후 입력기가 준비될 시간
const unsigned long IDLE_MS    = 300;     // 이 시간 동안 입력이 없으면 메시지 끝으로 판단
const uint8_t  SHIFT_DELAY_MS  = 4;       // Shift를 누른 뒤/떼기 전 기다리는 시간

// 한/영 전환 키. 대부분의 윈도우 PC는 KEY_LANG1(=한/영 키)로 동작합니다.
// 만약 전환이 안 되면 KEY_RIGHT_ALT 로 바꿔서 다시 업로드해 보세요.
#define TOGGLE_KEY KEY_LANG1

// ---- 두벌식 자판 매핑 ----
// 초성 19개: ㄱ ㄲ ㄴ ㄷ ㄸ ㄹ ㅁ ㅂ ㅃ ㅅ ㅆ ㅇ ㅈ ㅉ ㅊ ㅋ ㅌ ㅍ ㅎ
const char* const CHO[19] = {
  "r","R","s","e","E","f","a","q","Q","t","T","d","w","W","c","z","x","v","g"
};
// 중성 21개: ㅏ ㅐ ㅑ ㅒ ㅓ ㅔ ㅕ ㅖ ㅗ ㅘ ㅙ ㅚ ㅛ ㅜ ㅝ ㅞ ㅟ ㅠ ㅡ ㅢ ㅣ
const char* const JUNG[21] = {
  "k","o","i","O","j","p","u","P","h","hk","ho","hl","y","n","nj","np","nl","b","m","ml","l"
};
// 종성 28개: (없음) ㄱ ㄲ ㄳ ㄴ ㄵ ㄶ ㄷ ㄹ ㄺ ㄻ ㄼ ㄽ ㄾ ㄿ ㅀ ㅁ ㅂ ㅄ ㅅ ㅆ ㅇ ㅈ ㅊ ㅋ ㅌ ㅍ ㅎ
const char* const JONG[28] = {
  "","r","R","rt","s","sw","sg","e","f","fr","fa","fq","ft","fx","fv","fg",
  "a","q","qt","t","T","d","w","c","z","x","v","g"
};
// 낱자음 30개 (ㄱ~ㅎ, 예: "ㅋㅋㅋ")
const char* const COMPAT_CONS[30] = {
  "r","R","rt","s","sw","sg","e","E","f","fr","fa","fq","ft","fx","fv","fg",
  "a","q","Q","qt","t","T","d","w","W","c","z","x","v","g"
};

bool hangulMode = false;          // 현재 PC가 한글 모드라고 보는지
unsigned long lastByteAt = 0;     // 마지막으로 데이터를 받은 시각

void setHangulMode(bool on) {
  if (hangulMode == on) return;
  Keyboard.write(TOGGLE_KEY);
  delay(TOGGLE_DELAY_MS);
  hangulMode = on;
}

// Shift가 필요한 문자(US 자판 기준)와, Shift 없이 누르는 원래 키
const char SHIFTED[] = "~!@#$%^&*()_+{}|:\"<>?";
const char BASE[]    = "`1234567890-=[]\\;',./";

// ASCII 문자 하나 입력.
// 대문자·기호처럼 Shift가 필요한 문자는 [Shift 누름] → [키 입력] → [Shift 뗌]을
// 따로따로 보낸다. 한 번에 같이 보내면 PC에 따라 Shift가 무시되어 소문자로 찍힌다.
void typeAscii(uint8_t c) {
  char base = 0;
  if (c >= 'A' && c <= 'Z') {
    base = c + ('a' - 'A');
  } else if (c != 0) {
    const char* p = strchr(SHIFTED, c);
    if (p) base = BASE[p - SHIFTED];
  }
  if (base) {
    Keyboard.press(KEY_LEFT_SHIFT);
    delay(SHIFT_DELAY_MS);
    Keyboard.write((uint8_t)base);
    delay(SHIFT_DELAY_MS);
    Keyboard.release(KEY_LEFT_SHIFT);
  } else {
    Keyboard.write(c);
  }
  delay(KEY_DELAY_MS);
}

void typeKeys(const char* s) {
  while (*s) typeAscii((uint8_t)*s++);
}

bool isAsciiLetter(uint32_t cp) {
  return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z');
}

// 문자 하나(유니코드 코드포인트)를 키 입력으로 바꾼다
void handleCodepoint(uint32_t cp) {
  if (cp == '\r') return;
  if (cp == '\n') { Keyboard.write(KEY_ENTER); delay(KEY_DELAY_MS); return; }

  if (cp < 0x80) {
    // 영문 알파벳만 영문 모드가 필요. 숫자·공백·기호는 어느 모드든 같으므로 전환 안 함
    if (isAsciiLetter(cp)) setHangulMode(false);
    typeAscii((uint8_t)cp);
  } else if (cp >= 0xAC00 && cp <= 0xD7A3) {   // 완성형 한글 (가~힣)
    setHangulMode(true);
    uint16_t s = cp - 0xAC00;
    typeKeys(CHO[s / 588]);
    typeKeys(JUNG[(s % 588) / 28]);
    typeKeys(JONG[s % 28]);
  } else if (cp >= 0x3131 && cp <= 0x314E) {   // 낱자음 ㄱ~ㅎ
    setHangulMode(true);
    typeKeys(COMPAT_CONS[cp - 0x3131]);
  } else if (cp >= 0x314F && cp <= 0x3163) {   // 낱모음 ㅏ~ㅣ
    setHangulMode(true);
    typeKeys(JUNG[cp - 0x314F]);
  }
  // 그 외 문자(이모지 등)는 무시
}

// ---- UTF-8 바이트 → 문자 조립 ----
uint32_t cpBuf = 0;
uint8_t need = 0;   // 남은 이어지는 바이트 수

void feedByte(uint8_t b) {
  if (need == 0) {
    if (b < 0x80)                { handleCodepoint(b); }
    else if ((b & 0xE0) == 0xC0) { cpBuf = b & 0x1F; need = 1; }
    else if ((b & 0xF0) == 0xE0) { cpBuf = b & 0x0F; need = 2; }
    else if ((b & 0xF8) == 0xF0) { cpBuf = b & 0x07; need = 3; }
    // 잘못된 바이트는 무시
  } else if ((b & 0xC0) == 0x80) {
    cpBuf = (cpBuf << 6) | (b & 0x3F);
    if (--need == 0) handleCodepoint(cpBuf);
  } else {
    need = 0;        // 깨진 순서: 버리고 이 바이트부터 다시 시작
    feedByte(b);
  }
}

void setup() {
  Serial1.begin(BAUD);
  Keyboard.begin();
}

void loop() {
  while (Serial1.available()) {
    feedByte(Serial1.read());
    lastByteAt = millis();
  }
  // 메시지가 끝났으면 영문 모드로 복귀 (PC 상태와 장치 상태를 맞춰 두기 위해)
  if (hangulMode && millis() - lastByteAt > IDLE_MS) {
    setHangulMode(false);
  }
}
