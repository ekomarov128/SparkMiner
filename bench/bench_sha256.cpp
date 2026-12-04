// CPU benchmarks for the software SHA-256 used by the miner
// (src/mining/miner_sha256.cpp).
//
// miner_sha256_header() is the inner loop of the Core 0 mining task on every
// board: one call per nonce. miner_sha256_midstate() runs once per job, and
// miner_sha256() is the generic single SHA-256.
//
// The input is the Bitcoin genesis block header, so the result can be checked
// against a known hash before any benchmark runs.

#include <benchmark/benchmark.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "miner_sha256.h"

namespace {

// Serialized 80-byte header of block 0, as it is hashed on the wire.
const uint8_t kGenesisHeader[80] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x3b, 0xa3, 0xed, 0xfd, 0x7a, 0x7b, 0x12, 0xb2, 0x7a, 0xc7, 0x2c, 0x3e,
    0x67, 0x76, 0x8f, 0x61, 0x7f, 0xc8, 0x1b, 0xc3, 0x88, 0x8a, 0x51, 0x32, 0x3a, 0x9f, 0xb8, 0xaa,
    0x4b, 0x1e, 0x5e, 0x4a, 0x29, 0xab, 0x5f, 0x49, 0xff, 0xff, 0x00, 0x1d, 0x1d, 0xac, 0x2b, 0x7c,
};

// Block 0 hash, 000000000019d6...8ce26f, in digest byte order (reversed display order).
const uint8_t kGenesisDigest[32] = {
    0x6f, 0xe2, 0x8c, 0x0a, 0xb6, 0xf1, 0xb3, 0x72, 0xc1, 0xa6, 0xa2, 0x46, 0xae, 0x63, 0xf7, 0x4f,
    0x93, 0x1e, 0x83, 0x65, 0xe1, 0x5a, 0x08, 0x9c, 0x68, 0xd6, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00,
};

block_header_t genesis_header() {
    block_header_t hb;
    static_assert(sizeof(hb) == sizeof(kGenesisHeader), "block header must be 80 bytes");
    memcpy(&hb, kGenesisHeader, sizeof(hb));
    return hb;
}

[[noreturn]] void fail(const char *what) {
    fprintf(stderr, "sparkminer_bench: self-check failed: %s\n", what);
    abort();
}

// Make sure the code under benchmark still computes the right hash, so a
// change that breaks SHA-256 cannot show up as a speedup.
void self_check() {
    block_header_t hb = genesis_header();

    sha256_hash_t midstate, out;
    miner_sha256_midstate(&midstate, &hb);
    if (!miner_sha256_header(&midstate, &out, &hb)) fail("miner_sha256_header rejected the genesis nonce");
    if (memcmp(out.bytes, kGenesisDigest, 32) != 0) fail("miner_sha256_header digest mismatch");

    sha256_hash_t first, second;
    miner_sha256(&first, (uint8_t *)kGenesisHeader, sizeof(kGenesisHeader));
    miner_sha256(&second, first.bytes, 32);
    if (memcmp(second.bytes, kGenesisDigest, 32) != 0) fail("miner_sha256 double hash mismatch");
}

}  // namespace

// Core 0 mining loop: one midstate per job, then a double SHA-256 per nonce.
static void BM_MineNonces(benchmark::State &state) {
    const uint32_t nonces = static_cast<uint32_t>(state.range(0));
    block_header_t hb = genesis_header();
    sha256_hash_t midstate, ctx;
    miner_sha256_midstate(&midstate, &hb);

    for (auto _ : state) {
        uint32_t candidates = 0;
        hb.nonce = 0;
        for (uint32_t i = 0; i < nonces; i++) {
            candidates += miner_sha256_header(&midstate, &ctx, &hb);
            hb.nonce++;
        }
        benchmark::DoNotOptimize(candidates);
        benchmark::DoNotOptimize(ctx);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * nonces);
}
BENCHMARK(BM_MineNonces)->Arg(1)->Arg(4096);

// Per-job work: SHA-256 state after the first 64 bytes of the header.
static void BM_Midstate(benchmark::State &state) {
    block_header_t hb = genesis_header();
    sha256_hash_t midstate;
    for (auto _ : state) {
        benchmark::DoNotOptimize(hb);
        miner_sha256_midstate(&midstate, &hb);
        benchmark::DoNotOptimize(midstate);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_Midstate);

// Full double SHA-256 of an 80-byte header, without the midstate shortcut.
static void BM_DoubleSha256Header(benchmark::State &state) {
    uint8_t header[80];
    memcpy(header, kGenesisHeader, sizeof(header));
    sha256_hash_t first, second;
    for (auto _ : state) {
        benchmark::DoNotOptimize(header);
        miner_sha256(&first, header, sizeof(header));
        miner_sha256(&second, first.bytes, 32);
        benchmark::DoNotOptimize(second);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_DoubleSha256Header);

// Generic SHA-256 over message sizes typical of coinbase transactions.
static void BM_Sha256(benchmark::State &state) {
    const size_t len = static_cast<size_t>(state.range(0));
    std::vector<uint8_t> msg(len);
    for (size_t i = 0; i < len; i++) msg[i] = static_cast<uint8_t>(i * 31 + 7);
    sha256_hash_t out;
    for (auto _ : state) {
        benchmark::DoNotOptimize(msg.data());
        miner_sha256(&out, msg.data(), len);
        benchmark::DoNotOptimize(out);
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * len);
}
BENCHMARK(BM_Sha256)->Arg(64)->Arg(256)->Arg(1024);

int main(int argc, char **argv) {
    self_check();
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return 0;
}
