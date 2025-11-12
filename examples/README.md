# Diff WASM 예제

## 실행 방법

### 1. HTTP 서버 시작

```bash
cd /root/prj/diff-wasm/examples
./start-server.sh
```

또는 직접:

```bash
python3 -m http.server 8888
```

### 2. 브라우저에서 열기

브라우저에서 다음 주소를 여세요:
```
http://localhost:8888/index.html
```

### 3. 사용 방법

1. 파일 타입 선택 (Python, YAML, Text, JSON)
2. 파일명과 내용 입력 (또는 예제 데이터 사용)
3. "비교 실행" 버튼 클릭
4. 결과 확인:
   - 통계 (추가/삭제/수정 개수)
   - 변경 내역 (각 변경 항목)
   - 전체 JSON 결과

## 서버 종료

```bash
# 실행 중인 서버 찾기
lsof -i :8888

# 프로세스 종료 (PID는 위에서 확인)
kill <PID>
```
