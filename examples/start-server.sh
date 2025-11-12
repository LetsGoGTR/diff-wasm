#!/bin/bash

# HTTP 서버 시작 스크립트
cd "$(dirname "$0")"

PORT=8888

# 이미 실행 중인 서버가 있는지 확인
if lsof -Pi :$PORT -sTCP:LISTEN -t >/dev/null 2>&1; then
    echo "서버가 이미 포트 $PORT 에서 실행 중입니다."
    echo "브라우저에서 http://localhost:$PORT/index.html 를 여세요."
else
    echo "HTTP 서버를 포트 $PORT 에서 시작합니다..."
    python3 -m http.server $PORT &
    SERVER_PID=$!
    sleep 1

    if ps -p $SERVER_PID > /dev/null; then
        echo "✓ 서버가 성공적으로 시작되었습니다!"
        echo "  브라우저에서 http://localhost:$PORT/index.html 를 여세요."
        echo "  서버를 종료하려면: kill $SERVER_PID"
    else
        echo "✗ 서버 시작에 실패했습니다."
        exit 1
    fi
fi
