# PhoneBridge

아이폰·아이패드에서 쓴 글을 Arduino Pro Micro + HM-10(BLE)을 거쳐 PC에 키보드 입력으로 보내는 웹앱.

- 웹앱: https://joono210.github.io/phonebridge/ (Safari 대신 **Bluefy** 앱으로 열기)
- 아두이노 스케치: `arduino/hangul_auto.ino` (라이브러리: HID-Project by NicoHood)

## 배선
| HM-10 | Pro Micro |
|---|---|
| VCC | VCC |
| GND | GND |
| TXD | RXI |

## 사용 전
- PC는 영문 입력 모드, Caps Lock 끄기, 입력할 곳에 커서 두기
