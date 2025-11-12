#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <json/json.h>

// WASM용 DiffTree 어댑터 (메모리 기반)
// 원본 DiffTree는 filesystem을 사용하지만, WASM에서는 메모리 기반으로 작동
namespace treediff {

// 파일 정보 구조체 (filesystem 대신 메모리 기반)
struct FileInfo {
    std::string path;      // 상대 경로 (예: "src/main.py")
    std::string content;   // 파일 전체 내용
    std::string hash;      // SHA256 해시 (비어있으면 content에서 자동 계산)
};

// 비교 결과 구조체
struct Change {
    char kind;           // 'A'(added), 'D'(deleted), 'M'(modified)
    std::string path;    // 파일 경로
};

struct Result {
    std::string leftName;   // 왼쪽 워크스페이스 이름
    std::string rightName;  // 오른쪽 워크스페이스 이름
    std::vector<Change> changes;
    size_t added{0}, removed{0}, modified{0};
    size_t total() const { return added + removed + modified; }
};

// 1) 해시 계산 함수 (DiffTree의 Sha256OfString 사용)
std::string Sha256OfString(const std::string& x);

// 2) 파일 목록 비교 (filesystem 없이)
Result CompareDirs(
    const std::vector<FileInfo>& filesA,
    const std::vector<FileInfo>& filesB,
    const std::string& nameA = "A",
    const std::string& nameB = "B"
);

// 3) 비교 결과 → JSON
Json::Value BuildJsonValue(const Result& r);

// 4) 전체 파이프라인 (파일 목록 기반)
Json::Value Run(
    const std::vector<FileInfo>& filesA,
    const std::vector<FileInfo>& filesB,
    const std::string& nameA = "A",
    const std::string& nameB = "B"
);

// 내부 SHA256 구현
struct SHA256 {
    uint32_t s[8];
    uint64_t bitlen;
    uint8_t buf[64];
    size_t blen;

    static inline uint32_t R(uint32_t x, uint32_t n){ return (x>>n)|(x<<(32U-n)); }
    static inline uint32_t ch(uint32_t x,uint32_t y,uint32_t z){ return (x&y)^(~x&z); }
    static inline uint32_t maj(uint32_t x,uint32_t y,uint32_t z){ return (x&y)^(x&z)^(y&z); }
    static inline uint32_t e0(uint32_t x){ return R(x,2)^R(x,13)^R(x,22); }
    static inline uint32_t e1(uint32_t x){ return R(x,6)^R(x,11)^R(x,25); }
    static inline uint32_t s0(uint32_t x){ return R(x,7)^R(x,18)^(x>>3); }
    static inline uint32_t s1(uint32_t x){ return R(x,17)^R(x,19)^(x>>10); }

    static constexpr uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };

    void init();
    void transform(const uint8_t *d);
    void update(const void* in, size_t len);
    void final(uint8_t out[32]);
};

// 내부 헬퍼
std::string ToHex(const unsigned char* h, size_t n);

} // namespace treediff
