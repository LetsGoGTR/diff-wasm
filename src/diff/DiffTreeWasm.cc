#include "DiffTreeWasm.h"
#include "DiffTree.h"
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iomanip>

namespace treediff {

// SHA256 구현 (DiffTree의 구현 활용)
void SHA256::init() {
    s[0] = 0x6a09e667; s[1] = 0xbb67ae85; s[2] = 0x3c6ef372; s[3] = 0xa54ff53a;
    s[4] = 0x510e527f; s[5] = 0x9b05688c; s[6] = 0x1f83d9ab; s[7] = 0x5be0cd19;
    bitlen = 0; blen = 0;
}

void SHA256::transform(const uint8_t *d) {
    uint32_t m[64], a,b,c,e,f,g,h, t1,t2;
    for (int i = 0, j = 0; i < 16; ++i, j += 4)
        m[i] = ((uint32_t)d[j]<<24)|((uint32_t)d[j+1]<<16)|((uint32_t)d[j+2]<<8)|(uint32_t)d[j+3];
    for (int i = 16; i < 64; ++i)
        m[i] = s1(m[i-2]) + m[i-7] + s0(m[i-15]) + m[i-16];
    a = s[0]; b = s[1]; c = s[2]; uint32_t d_ = s[3];
    e = s[4]; f = s[5]; g = s[6]; h = s[7];
    for (int i = 0; i < 64; ++i) {
        t1 = h + e1(e) + ch(e,f,g) + K[i] + m[i];
        t2 = e0(a) + maj(a,b,c);
        h = g; g = f; f = e; e = d_ + t1;
        d_ = c; c = b; b = a; a = t1 + t2;
    }
    s[0] += a; s[1] += b; s[2] += c; s[3] += d_;
    s[4] += e; s[5] += f; s[6] += g; s[7] += h;
}

void SHA256::update(const void* in, size_t len) {
    auto data = static_cast<const uint8_t*>(in);
    for (size_t i = 0; i < len; ++i) {
        buf[blen++] = data[i];
        if (blen == 64) {
            transform(buf);
            bitlen += 512;
            blen = 0;
        }
    }
}

void SHA256::final(uint8_t out[32]) {
    size_t i = blen;
    buf[i++] = 0x80;
    if (blen < 56) {
        while (i < 56) buf[i++] = 0;
    } else {
        while (i < 64) buf[i++] = 0;
        transform(buf);
        std::memset(buf, 0, 56);
    }
    bitlen += blen * 8;
    for (int j = 7; j >= 0; --j) buf[56 + j] = (uint8_t)(bitlen >> (8*(7-j)));
    transform(buf);
    for (int j = 0; j < 8; ++j)
        for (int k = 3; k >= 0; --k)
            out[j*4 + (3-k)] = (uint8_t)(s[j] >> (8*k));
}

std::string ToHex(const unsigned char* h, size_t n) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < n; ++i)
        oss << std::setw(2) << (unsigned)h[i];
    return oss.str();
}

std::string Sha256OfString(const std::string& x) {
    SHA256 ctx;
    ctx.init();
    ctx.update(x.data(), x.size());
    uint8_t hash[32];
    ctx.final(hash);
    return ToHex(hash, 32);
}

// 파일 목록 비교 (메모리 기반)
Result CompareDirs(
    const std::vector<FileInfo>& filesA,
    const std::vector<FileInfo>& filesB,
    const std::string& nameA,
    const std::string& nameB)
{
    Result result;
    result.leftName = nameA;
    result.rightName = nameB;

    // Build hash maps
    std::unordered_map<std::string, std::string> mapA; // path -> hash
    std::unordered_map<std::string, std::string> mapB;

    for (const auto& f : filesA) {
        std::string h = f.hash.empty() ? Sha256OfString(f.content) : f.hash;
        mapA[f.path] = h;
    }

    for (const auto& f : filesB) {
        std::string h = f.hash.empty() ? Sha256OfString(f.content) : f.hash;
        mapB[f.path] = h;
    }

    // Find added, deleted, modified
    for (const auto& [path, hashA] : mapA) {
        auto it = mapB.find(path);
        if (it == mapB.end()) {
            // Deleted
            result.changes.push_back({'D', path});
            result.removed++;
        } else if (it->second != hashA) {
            // Modified
            result.changes.push_back({'M', path});
            result.modified++;
        }
    }

    for (const auto& [path, hashB] : mapB) {
        if (mapA.find(path) == mapA.end()) {
            // Added
            result.changes.push_back({'A', path});
            result.added++;
        }
    }

    // Sort changes by path for consistent output
    std::sort(result.changes.begin(), result.changes.end(),
              [](const Change& a, const Change& b) { return a.path < b.path; });

    return result;
}

// 비교 결과 → JSON
Json::Value BuildJsonValue(const Result& r) {
    Json::Value root(Json::objectValue);

    // Base info
    Json::Value base(Json::objectValue);
    base["name"] = r.leftName;
    root["base"] = base;

    // Compare info
    Json::Value compare(Json::objectValue);
    compare["name"] = r.rightName;
    root["compare"] = compare;

    // Statistics
    Json::Value stats(Json::objectValue);
    stats["added"] = Json::Value::UInt64(r.added);
    stats["deleted"] = Json::Value::UInt64(r.removed);
    stats["modified"] = Json::Value::UInt64(r.modified);
    stats["totalChanges"] = Json::Value::UInt64(r.total());
    root["statistics"] = stats;

    // Changes
    Json::Value changes(Json::arrayValue);
    for (const auto& ch : r.changes) {
        Json::Value item(Json::objectValue);

        switch (ch.kind) {
            case 'A':
                item["type"] = "added";
                item["path"] = ch.path;
                item["baseValue"] = Json::nullValue;
                item["baseLineNumber"] = Json::nullValue;
                item["baseLineCount"] = 0;
                item["compareValue"] = ch.path;
                item["compareLineNumber"] = 1;
                item["compareLineCount"] = 1;
                break;
            case 'D':
                item["type"] = "deleted";
                item["path"] = ch.path;
                item["baseValue"] = ch.path;
                item["baseLineNumber"] = 1;
                item["baseLineCount"] = 1;
                item["compareValue"] = Json::nullValue;
                item["compareLineNumber"] = Json::nullValue;
                item["compareLineCount"] = 0;
                break;
            case 'M':
                item["type"] = "modified";
                item["path"] = ch.path;
                item["baseValue"] = ch.path;
                item["baseLineNumber"] = 1;
                item["baseLineCount"] = 1;
                item["compareValue"] = ch.path;
                item["compareLineNumber"] = 1;
                item["compareLineCount"] = 1;
                break;
        }

        changes.append(item);
    }
    root["changes"] = changes;

    return root;
}

// 전체 파이프라인
Json::Value Run(
    const std::vector<FileInfo>& filesA,
    const std::vector<FileInfo>& filesB,
    const std::string& nameA,
    const std::string& nameB)
{
    Result result = CompareDirs(filesA, filesB, nameA, nameB);
    return BuildJsonValue(result);
}

} // namespace treediff
