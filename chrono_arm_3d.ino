// ChronoArm-3D: 3-DOF Teach-and-Replay Cobot Arm with I2C LCD Telemetry & PIR Safety Curtain
// Target: Arduino Uno R3 (Autodesk Tinkercad Circuits Verified Firmware)
// Note: Uses Wire.h direct MCP23008 I2C LCD driver (0x20) + Servo.h + non-blocking micros() piezo

#include <Wire.h>
#include <Servo.h>

#define P_REC 2
#define P_PLY 3
#define P_HOM 4
#define P_EST 5
#define P_PIR 6
#define P_BUZ 7
#define P_SB 8
#define P_SS 9
#define P_SE 10
#define P_R 11
#define P_G 12
#define P_B 13

const uint8_t JMIN[3] = {0, 20, 15};
const uint8_t JMAX[3] = {180, 160, 165};
const uint8_t JPOT[3] = {A0, A1, A2};
const uint8_t BPIN[4] = {P_REC, P_PLY, P_HOM, P_EST};

Servo srv[3];

void mcpWr(uint8_t r, uint8_t v) {
  Wire.beginTransmission(0x20); Wire.write(r); Wire.write(v); Wire.endTransmission();
}
void lcdNib(uint8_t n, uint8_t rs) {
  uint8_t d = 0x80 | (rs ? 0x02 : 0) | ((n & 15) << 3);
  mcpWr(9, d | 0x04);
  mcpWr(9, d);
}
void lcdByte(uint8_t v, uint8_t rs) { lcdNib(v >> 4, rs); lcdNib(v & 15, rs); }
void lcdInit() {
  Wire.begin();
  mcpWr(0, 0);
  delay(50);
  lcdNib(3, 0); delay(5); lcdNib(3, 0); delay(5); lcdNib(3, 0); lcdNib(2, 0);
  lcdByte(0x28, 0); lcdByte(0x0C, 0); lcdByte(0x01, 0); delay(2); lcdByte(0x06, 0);
}
void lcdPrintRow(uint8_t row, const char* s) {
  lcdByte(row ? 0xC0 : 0x80, 0);
  for (uint8_t i = 0; i < 16; i++) lcdByte((uint8_t)s[i], 1);
}

uint8_t mode = 0; // 0=TEACH,1=PLAY,2=PAUSED,3=HOLD,4=HOME,5=ESTOP
uint8_t wps[24][3];
uint8_t nSt = 0, tIdx = 0;
uint16_t cur10[3] = {900, 900, 900};
uint8_t potTgt[3] = {90, 90, 90};
uint8_t homSnap[3] = {90, 90, 90};
uint8_t segA[3] = {90, 90, 90}, segB[3] = {90, 90, 90};
uint16_t segDur = 1200, segEl = 0, dwlEl = 0;
bool dwl = false, homOk = false, blk = false, bnr = false, dirty = true;

unsigned long pirMs = 0, motMs = 0, lcdMs = 0, blkMs = 0, almMs = 0, bnrEnd = 0;
char b0[17], b1[17], p0[17], p1[17];

bool bLast[4] = {1,1,1,1}, bSt[4] = {1,1,1,1}, bLng[4] = {0,0,0,0};
unsigned long bChg[4] = {0,0,0,0}, bPrs[4] = {0,0,0,0};

uint16_t buzHalf = 0;
unsigned long buzEnd = 0, buzUs = 0;
bool buzOut = false;
uint16_t nextF = 0; uint8_t nextD = 0; unsigned long nextAt = 0;

void buz(uint16_t f, uint8_t d) {
  if (!f || !d) { buzHalf = 0; digitalWrite(P_BUZ, 0); return; }
  buzHalf = (uint16_t)(500000UL / f);
  buzEnd = millis() + d;
  buzUs = micros();
}
void buz2(uint16_t f1, uint8_t d1, uint16_t f2, uint8_t d2, uint8_t gap) {
  buz(f1, d1);
  nextF = f2; nextD = d2; nextAt = millis() + d1 + gap;
}

uint8_t deg(uint8_t i) {
  uint8_t d = (uint8_t)((cur10[i] + 5U) / 10U);
  if (d < JMIN[i]) return JMIN[i];
  if (d > JMAX[i]) return JMAX[i];
  return d;
}
void wrSrv() { for (uint8_t i = 0; i < 3; i++) srv[i].write(deg(i)); }

void setLed(unsigned long now) {
  static const uint8_t C[6] = {4, 2, 5, 3, 6, 1};
  uint8_t m = C[mode];
  if (mode == 3 || mode == 5) {
    if (now - blkMs >= 220) { blkMs = now; blk = !blk; }
    if (!blk) m = 0;
  }
  digitalWrite(P_R, m & 1);
  digitalWrite(P_G, (m >> 1) & 1);
  digitalWrite(P_B, (m >> 2) & 1);
}

void pad16(char* d, const char* s) {
  uint8_t i = 0;
  while (i < 16 && s[i]) { d[i] = s[i]; i++; }
  while (i < 16) d[i++] = ' ';
  d[16] = 0;
}
void putN(char* d, uint16_t v, uint8_t n) {
  while (n--) { d[n] = '0' + (v % 10); v /= 10; }
}
void fmtA(char* r1, uint8_t b, uint8_t s, uint8_t e) {
  pad16(r1, "B000 S000 E000");
  putN(r1 + 1, b, 3); putN(r1 + 6, s, 3); putN(r1 + 11, e, 3);
}
void shBnr(const char* l0, const char* l1, unsigned long now) {
  pad16(b0, l0); pad16(b1, l1); bnr = true; bnrEnd = now + 1100; dirty = true;
}

void updLcd(unsigned long now) {
  if (bnr && (long)(now - bnrEnd) >= 0) { bnr = false; dirty = true; }
  if (!dirty && now - lcdMs < 180) return;
  lcdMs = now; dirty = false;
  char r0[17], r1[17];
  if (bnr) { memcpy(r0, b0, 17); memcpy(r1, b1, 17); }
  else if (mode == 3) { pad16(r0, "! SAFETY HOLD !"); pad16(r1, "CLEAR WORKZONE"); }
  else if (mode == 5) { pad16(r0, "!! E-STOP LOCK !"); pad16(r1, "PRESS ESTOP RST"); }
  else {
    fmtA(r1, deg(0), deg(1), deg(2));
    if (mode == 0 || mode == 4) {
      pad16(r0, mode == 0 ? "TEACH  STEPS:00" : "HOME   STEPS:00");
      putN(r0 + 13, nSt, 2);
    } else {
      pad16(r0, mode == 1 ? "PLAY STEP 00/00" : "PAUSE STP 00/00");
      putN(r0 + 10, tIdx + 1, 2); putN(r0 + 13, nSt, 2);
    }
  }
  if (strcmp(r0, p0)) { lcdPrintRow(0, r0); memcpy(p0, r0, 17); }
  if (strcmp(r1, p1)) { lcdPrintRow(1, r1); memcpy(p1, r1, 17); }
}

uint8_t rdPot(uint8_t i) {
  return (uint8_t)(JMIN[i] + (((uint32_t)analogRead(JPOT[i]) * (JMAX[i] - JMIN[i] + 1U)) >> 10));
}
void rdPots() {
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t rw = rdPot(i);
    int16_t d = (int16_t)rw - potTgt[i]; if (d < 0) d = -d;
    if (d >= 2 || rw == JMIN[i] || rw == JMAX[i]) potTgt[i] = rw;
  }
}

uint8_t pBtn(uint8_t i, unsigned long now) {
  bool rw = digitalRead(BPIN[i]);
  if (rw != bLast[i]) { bLast[i] = rw; bChg[i] = now; }
  if (now - bChg[i] >= 35 && rw != bSt[i]) {
    bSt[i] = rw;
    if (!rw) { bPrs[i] = now; bLng[i] = 0; return 1; }
    return bLng[i] ? 0 : 2;
  }
  if (!bSt[i] && !bLng[i] && now - bPrs[i] >= 1200) { bLng[i] = 1; return 3; }
  return 0;
}

void prWps() {
  char buf[20]; memcpy(buf, "STEPS:00", 9); putN(buf + 6, nSt, 2); Serial.println(buf);
  for (uint8_t i = 0; i < nSt; i++) {
    memcpy(buf, "#00 B000 S000 E000", 19);
    putN(buf + 1, i + 1, 2); putN(buf + 5, wps[i][0], 3);
    putN(buf + 10, wps[i][1], 3); putN(buf + 15, wps[i][2], 3);
    Serial.println(buf);
  }
}

void stSeg(unsigned long now) {
  for (uint8_t i = 0; i < 3; i++) { segA[i] = deg(i); segB[i] = wps[tIdx][i]; }
  segDur = (uint16_t)(2400U - (uint16_t)(((uint32_t)analogRead(A3) * 1951UL) >> 10));
  segEl = 0; dwlEl = 0; dwl = false; motMs = now; dirty = true;
  char buf[20]; memcpy(buf, "STEP 00/00 0000ms", 18);
  putN(buf + 5, tIdx + 1, 2); putN(buf + 8, nSt, 2); putN(buf + 11, segDur, 4);
  Serial.println(buf);
}

void setM(uint8_t m, unsigned long now) { mode = m; bnr = false; dirty = true; setLed(now); }

void goHld(unsigned long now) {
  pirMs = 0; blkMs = now; blk = true; buz2(920, 110, 920, 110, 45);
  setM(3, now); Serial.println("! SAFETY HOLD !");
}

void clrMem(unsigned long now) {
  nSt = 0; tIdx = 0; buz2(1320, 110, 740, 170, 45);
  shBnr("MEMORY CLEARED!", "STEPS:00", now);
  mode = 0; rdPots(); motMs = now; setLed(now);
  Serial.println("MEMORY CLEARED! STEPS:00");
}

void goHom(unsigned long now) {
  homOk = false; for (uint8_t i = 0; i < 3; i++) homSnap[i] = rdPot(i);
  motMs = now; buz(1175, 85); setM(4, now); Serial.println("HOME 90/90/90");
}

void togPly(unsigned long now) {
  if (mode == 1) { buz(880, 80); setM(2, now); Serial.println("PAUSED"); return; }
  if (mode != 2) {
    if (!nSt) { buz(320, 170); shBnr("NO STEPS SAVED!", "RECORD POSE 1ST", now); return; }
    tIdx = 0; stSeg(now);
  }
  if (digitalRead(P_PIR)) goHld(now);
  else { motMs = now; if (mode == 2) buz(1245, 80); else buz2(1047, 70, 1568, 90, 0); setM(1, now); Serial.println("PLAY"); }
}

void togEst(unsigned long now) {
  if (mode != 5) {
    nextF = 0; buzHalf = 0; digitalWrite(P_BUZ, 0); blkMs = now; blk = true; almMs = now;
    setM(5, now); buz(1000, 180); Serial.println("E-STOP LOCK!");
  } else {
    buzHalf = 0; digitalWrite(P_BUZ, 0); nextF = 0; buz(1480, 110);
    rdPots(); motMs = now; setM(0, now); Serial.println("E-STOP CLEARED -> TEACH");
  }
}

void setup() {
  for (uint8_t i = 0; i < 4; i++) pinMode(BPIN[i], INPUT_PULLUP);
  pinMode(P_PIR, INPUT); pinMode(P_BUZ, OUTPUT);
  pinMode(P_R, OUTPUT); pinMode(P_G, OUTPUT); pinMode(P_B, OUTPUT);
  Serial.begin(9600); lcdInit();
  srv[0].attach(P_SB); srv[1].attach(P_SS); srv[2].attach(P_SE);
  wrSrv(); rdPots();
  unsigned long now = millis(); motMs = now; setLed(now); updLcd(now);
  Serial.println("=== ChronoArm-3D Cobot Controller Online ===");
}

void loop() {
  unsigned long now = millis();
  if (buzHalf) {
    if ((long)(now - buzEnd) >= 0) { buzHalf = 0; buzOut = 0; digitalWrite(P_BUZ, 0); }
    else if ((unsigned long)(micros() - buzUs) >= buzHalf) { buzUs = micros(); buzOut = !buzOut; digitalWrite(P_BUZ, buzOut); }
  }
  if (nextF && (long)(now - nextAt) >= 0) { buz(nextF, nextD); nextF = 0; }

  if (pBtn(3, now) == 1) togEst(now);
  uint8_t r = pBtn(0, now), p = pBtn(1, now), h = pBtn(2, now);
  if (mode == 5) {
    if (r == 1 || p == 1 || h >= 2) Serial.println("[LOCKED] E-Stop active; input ignored.");
    if (now - almMs >= 650) { almMs = now; buz(1000, 150); }
  } else {
    if (r == 1) {
      if (mode == 1 || mode == 2 || mode == 3) { rdPots(); setM(0, now); }
      else if (nSt >= 24) { buz(320, 170); shBnr("MEMORY FULL!", "MAX 24 STEPS", now); }
      else {
        uint8_t b = deg(0), s = deg(1), e = deg(2);
        wps[nSt][0] = b; wps[nSt][1] = s; wps[nSt][2] = e; nSt++;
        buz2(988, 65, 1319, 85, 0);
        char l0[17], l1[17]; pad16(l0, "SAVED STEP #00"); putN(l0 + 12, nSt, 2);
        fmtA(l1, b, s, e); shBnr(l0, l1, now);
        if (mode == 4) { mode = 0; rdPots(); }
        prWps();
      }
    }
    if (p == 1) togPly(now);
    if (h == 3) clrMem(now); else if (h == 2) goHom(now);
  }
  while (Serial.available() > 0) {
    char c = (char)Serial.read(); if (c >= 'a' && c <= 'z') c -= 32;
    if (c == 'L') prWps();
    else if (c == 'E') togEst(now);
    else if (mode != 5) {
      if (c == 'C') clrMem(now); else if (c == 'H') goHom(now); else if (c == 'P') togPly(now);
    }
  }
  if (mode == 1 && digitalRead(P_PIR)) goHld(now);
  else if (mode == 3) {
    if (digitalRead(P_PIR)) pirMs = 0;
    else if (!pirMs) pirMs = now;
    else if (now - pirMs >= 300) { motMs = now; buz(1245, 80); setM(1, now); Serial.println("RESUMED"); }
  } else if ((mode == 0 || mode == 4 || mode == 1) && (now - motMs >= 20)) {
    uint16_t dt = (uint16_t)(now - motMs); if (dt > 60) dt = 60; motMs = now;
    if (mode == 0 || mode == 4) {
      if (mode == 0) rdPots();
      for (uint8_t i = 0; i < 3; i++) {
        int16_t t = (int16_t)(mode == 4 ? 90 : potTgt[i]) * 10;
        int16_t d = t - (int16_t)cur10[i];
        cur10[i] = (d <= 35 && d >= -35) ? (uint16_t)t : (uint16_t)((int16_t)cur10[i] + (d > 0 ? 35 : -35));
      }
      wrSrv();
      if (mode == 4) {
        if (!homOk && cur10[0] == 900 && cur10[1] == 900 && cur10[2] == 900) homOk = true;
        if (homOk) for (uint8_t i = 0; i < 3; i++) {
          int16_t d = (int16_t)rdPot(i) - homSnap[i];
          if (d >= 6 || d <= -6) { rdPots(); setM(0, now); break; }
        }
      }
    } else if (!dwl) {
      segEl += dt;
      uint32_t u = (segEl >= segDur) ? 256UL : (((uint32_t)segEl << 8) / segDur);
      uint32_t s = (u * u * (768UL - 2UL * u)) >> 16;
      for (uint8_t i = 0; i < 3; i++) {
        int32_t a10 = (int32_t)segA[i] * 10L;
        int32_t dl = ((int32_t)segB[i] - segA[i]) * 10L * (int32_t)s;
        cur10[i] = (uint16_t)(a10 + (dl >= 0 ? (dl >> 8) : -((-dl) >> 8)));
      }
      wrSrv();
      if (u >= 256UL) { dwl = true; dwlEl = 0; }
    } else {
      dwlEl += dt;
      if (dwlEl >= 350) { tIdx = (tIdx + 1) % nSt; stSeg(now); }
    }
  }
  setLed(now); updLcd(now);
}
