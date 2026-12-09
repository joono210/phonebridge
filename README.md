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

## 홈 화면 / PWA
- iPhone·iPad: 단축어 앱 → URL 열기 → `bluefy://open?url=https://joono210.github.io/phonebridge/` → 홈 화면에 추가. 아이콘은 `icons/icon-180.png` 사용 가능. Bluefy 설치 필요.
- Safari 홈 화면 웹앱은 실행할 수 있지만 Web Bluetooth 연결은 지원되지 않음. Android·PC는 지원 브라우저의 설치 메뉴 사용.
- 서비스 워커를 지원하는 브라우저는 첫 온라인 실행 후 정적 앱 파일을 오프라인에서 사용 가능. Bluefy 지원 여부는 기기에서 확인 필요.
- 캐시는 네트워크 우선이며 사용자 입력, 파일 내용, BLE 데이터는 캐시에 저장하지 않음. 오프라인에서는 마지막 저장된 버전이 표시될 수 있음.
- 이전 버전으로 복구 시 온라인 상태에서 새로 열기. 필요하면 브라우저의 사이트 데이터/캐시를 지우기(임시 저장·기록도 삭제될 수 있음).
