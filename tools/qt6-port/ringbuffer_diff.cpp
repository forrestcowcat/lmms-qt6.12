/*
 * Qt port portions Copyright (c) 2026 Forrest Cowcat.
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Based on LMMS (GNU GPL version 2 or later).
 * This file is GPL version 3 or later (it links the ringbuffer library).
 * Third-party libraries used by this port (Qt, ...) remain
 * the copyright of their original authors, under their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
// Differential check: LMMS's new std-only LocklessRingBuffer against the old
// "ringbuffer" library it replaces. The same random sequence of writes, read(),
// read_max(), read_space(), free() and capacity() calls goes to both; every result
// and every value read must be identical. Not part of the LMMS package.
// Build (against the old library from an unported LMMS tree, src/3rdparty/ringbuffer):
//   g++ -std=c++20 -O2 -fsanitize=address,undefined -I<old>/src/3rdparty/ringbuffer/include -Iinclude \
//       -I<qt>/include/qt6 -I<qt>/include/qt6/QtCore tools/qt6-port/ringbuffer_diff.cpp \
//       <old>/src/3rdparty/ringbuffer/src/lib/ringbuffer.cpp -L<qt>/lib -lQt6Core
//   (the library also needs its generated ringbuffer-config.h and ringbuffer_export.h on the include path)
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include <ringbuffer/ringbuffer.h>   // old library (lmms-orig/src/3rdparty/ringbuffer)
#include "LocklessRingBuffer.h"      // new implementation

using namespace lmms;

static long long g_checks = 0, g_fail = 0;
#define CHECK(a, b) do { ++g_checks; if ((a) != (b)) { if (g_fail++ < 20) std::printf("MISMATCH %s:%d %s=%lld %s=%lld\n", __FILE__, __LINE__, #a, (long long)(a), #b, (long long)(b)); } } while (0)

template<class T>
static void run(std::uint64_t seed, std::size_t sz, int readers, int steps, bool negative)
{
	std::mt19937_64 rng(seed);
	ringbuffer_t<T> oldBuf(sz);
	LocklessRingBuffer<T> newBuf(sz);
	std::vector<std::unique_ptr<ringbuffer_reader_t<T>>> oldR;
	std::vector<std::unique_ptr<LocklessRingBufferReader<T>>> newR;
	for (int i = 0; i < readers; ++i)
	{
		oldR.push_back(std::make_unique<ringbuffer_reader_t<T>>(oldBuf));
		newR.push_back(std::make_unique<LocklessRingBufferReader<T>>(newBuf));
	}
	CHECK(oldBuf.maximum_eventual_write_space(), newBuf.capacity());
	T counter = 0;
	std::vector<T> src;
	for (int s = 0; s < steps; ++s)
	{
		const int op = static_cast<int>(rng() % 4);
		if (op == 0)
		{
			const std::size_t n = rng() % (sz + 3);
			src.resize(n);
			for (auto& v : src) { v = counter++; }
			const std::size_t wo = oldBuf.write(src.data(), n);
			std::size_t wn = newBuf.write(src.data(), n);
			if (negative && wn > 0) { --wn; } // the check must notice a wrong count
			CHECK(wo, wn);
		}
		else
		{
			const int r = readers ? static_cast<int>(rng() % readers) : 0;
			if (!readers) { CHECK(oldBuf.write_space(), newBuf.free()); continue; }
			const std::size_t n = rng() % (sz + 3);
			CHECK(oldR[r]->read_space(), newR[r]->read_space());
			if (op == 1)
			{
				auto a = oldR[r]->read_max(n);
				auto b = newR[r]->read_max(n);
				CHECK(a.size(), b.size());
				for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) { CHECK(a[i], b[i]); }
			}
			else if (op == 2)
			{
				auto a = oldR[r]->read(n);
				auto b = newR[r]->read(n);
				CHECK(a.size(), b.size());
				for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) { CHECK(a[i], b[i]); }
				// the old library's copy() over-reads when the range wraps (see wrapOverRead), so the
				// new copy() is checked against the values read through operator[] instead
				std::vector<T> cb(n + 1);
				CHECK(b.copy(cb.data(), n), n <= b.size());
				if (n <= b.size()) { for (std::size_t i = 0; i < n; ++i) { CHECK(cb[i], b[i]); } }
			}
			else
			{
				CHECK(oldBuf.write_space(), newBuf.free());
			}
		}
	}
}

// The old library: for a range that wraps past the end of the buffer, first_half_size()
// returns the whole range and second_half_size() 0, so copy() reads past the end of the
// buffer. Buffer of 8, reader at 6, 4 objects written (at 6, 7, 0, 1):
// correct split is 2 + 2. Prints what the old library says.
static bool oldCopyOverReads()
{
	ringbuffer_t<char> rb(8);
	ringbuffer_reader_t<char> rd(rb);
	const char data[6] = {1, 2, 3, 4, 5, 6};
	rb.write(data, 6);
	{ auto s = rd.read(6); }
	rb.write(data, 4);
	auto s = rd.read(4);
	std::printf("old library, wrapping read of 4 from position 6 in a buffer of 8: first half %zu, second half %zu (correct: 2, 2)\n",
		s.first_half_size(), s.second_half_size());
	return s.first_half_size() != 2;
}

int main(int argc, char** argv)
{
	const bool negative = argc > 1 && std::string_view(argv[1]) == "--negative";
	std::uint64_t seed = 1;
	for (std::size_t sz : {1u, 2u, 3u, 5u, 8u, 16u, 33u, 64u, 1000u, 1024u})
	{
		for (int readers : {0, 1, 2, 3})
		{
			for (int rep = 0; rep < 50; ++rep)
			{
				run<char>(seed++, sz, readers, 2000, negative);
			}
		}
	}
	if (!negative) { std::printf("old copy() over-reads: %s\n", oldCopyOverReads() ? "yes" : "no"); }
	std::printf("%s: %lld checks, %lld mismatches\n", negative ? "negative" : "ringbuffer_diff", g_checks, g_fail);
	return negative ? (g_fail > 0 ? 0 : 1) : (g_fail == 0 ? 0 : 1);
}
