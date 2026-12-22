/*
 * Qt port portions Copyright (c) 2026 Forrest Cowcat.
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Based on LMMS (GNU GPL version 2 or later).
 * This file is GPL version 3 or later, like LocklessRingBuffer.h, which it tests.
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
/*
 * LocklessRingBufferTest.cpp - tests for the std-only LocklessRingBuffer
 *
 * This file is part of LMMS - https://lmms.io
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program (see COPYING); if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA.
 *
 */

#include <QObject>
#include <QtTest>

#include <atomic>
#include <numeric>
#include <thread>
#include <vector>

#include "LocklessRingBuffer.h"

using lmms::LocklessRingBuffer;
using lmms::LocklessRingBufferReader;

class LocklessRingBufferTest : public QObject
{
	Q_OBJECT
private slots:
	//! the buffer rounds up to 2^n and guarantees half of it
	void Capacity()
	{
		QCOMPARE(LocklessRingBuffer<int>(1).capacity(), std::size_t{1});   // 2 objects (2^1 at least)
		QCOMPARE(LocklessRingBuffer<int>(8).capacity(), std::size_t{4});
		QCOMPARE(LocklessRingBuffer<int>(9).capacity(), std::size_t{8});   // 16
		QCOMPARE(LocklessRingBuffer<int>(16384).capacity(), std::size_t{8192});
	}

	void WriteThenRead()
	{
		LocklessRingBuffer<int> rb(16);
		LocklessRingBufferReader<int> rd(rb);
		QVERIFY(rd.empty());
		const std::vector<int> src{1, 2, 3, 4, 5};
		QCOMPARE(rb.write(src.data(), src.size()), std::size_t{5});
		QCOMPARE(rd.read_space(), std::size_t{5});
		{
			auto seq = rd.read_max(3);
			QCOMPARE(seq.size(), std::size_t{3});
			QCOMPARE(seq[0], 1);
			QCOMPARE(seq[2], 3);
			QCOMPARE(rd.read_space(), std::size_t{5}); // moves on only when the sequence is gone
		}
		QCOMPARE(rd.read_space(), std::size_t{2});
		QCOMPARE(rd.read(3).size(), std::size_t{0}); // read() is all or nothing
		QCOMPARE(rd.read(2).size(), std::size_t{2});
		QVERIFY(rd.empty());
	}

	//! a read that wraps past the end of the buffer: the old library's copy() read past
	//! the end here (first half = whole range); this one returns the right objects
	void CopyAcrossTheEnd()
	{
		LocklessRingBuffer<char> rb(8);
		LocklessRingBufferReader<char> rd(rb);
		const char first[6] = {1, 2, 3, 4, 5, 6};
		QCOMPARE(rb.write(first, 6), std::size_t{6});
		QCOMPARE(rd.read(6).size(), std::size_t{6}); // reader now at 6
		const char second[4] = {10, 11, 12, 13};    // stored at 6, 7, 0, 1
		QCOMPARE(rb.write(second, 4), std::size_t{4});
		char out[4] = {};
		QVERIFY(rd.read(4).copy(out, 4));
		QCOMPARE(out[0], char{10});
		QCOMPARE(out[1], char{11});
		QCOMPARE(out[2], char{12});
		QCOMPARE(out[3], char{13});
		char tooMany[5] = {};
		QVERIFY(!rd.read_max(5).copy(tooMany, 5));
	}

	//! every reader gets every object; the slowest reader limits the writer
	//! (buffer of 8: the writer may only enter a half once no reader is left in it)
	void TwoReaders()
	{
		LocklessRingBuffer<int> rb(8);
		LocklessRingBufferReader<int> fast(rb), slow(rb);
		std::vector<int> src(4);
		std::iota(src.begin(), src.end(), 0);
		QCOMPARE(rb.write(src.data(), 4), std::size_t{4});         // writer now at 4
		{ auto s = fast.read_max(); QCOMPARE(s.size(), std::size_t{4}); }
		QCOMPARE(rb.free(), std::size_t{3});                        // slow still reads 0..3: only up to 7
		{ auto s = slow.read_max(); QCOMPARE(s.size(), std::size_t{4}); QCOMPARE(s[3], 3); }
		QCOMPARE(rb.free(), std::size_t{7});                        // both left: the next half is free too
		QCOMPARE(rb.write(src.data(), 4), std::size_t{4});
		{ auto s = fast.read_max(); QCOMPARE(s.size(), std::size_t{4}); QCOMPARE(s[1], 1); }
		{ auto s = slow.read_max(); QCOMPARE(s.size(), std::size_t{4}); QCOMPARE(s[2], 2); }
	}

	//! one writer thread, two reader threads; every reader must see 0, 1, 2, ... in order
	void Threads()
	{
		constexpr int total = 2'000'000;
		LocklessRingBuffer<int> rb(1024);
		LocklessRingBufferReader<int> r1(rb), r2(rb);
		std::atomic<bool> ok1{true}, ok2{true};
		auto reader = [](LocklessRingBufferReader<int>& rd, std::atomic<bool>& ok) {
			int expected = 0;
			while (expected < total)
			{
				auto seq = rd.read_max(97);
				for (std::size_t i = 0; i < seq.size(); ++i)
				{
					if (seq[i] != expected++) { ok = false; return; }
				}
				if (seq.size() == 0) { std::this_thread::yield(); }
			}
		};
		std::thread t1(reader, std::ref(r1), std::ref(ok1));
		std::thread t2(reader, std::ref(r2), std::ref(ok2));
		std::vector<int> chunk(61);
		int next = 0;
		while (next < total)
		{
			const int n = std::min<int>(static_cast<int>(chunk.size()), total - next);
			for (int i = 0; i < n; ++i) { chunk[i] = next + i; }
			std::size_t done = 0;
			while (done < static_cast<std::size_t>(n))
			{
				const std::size_t w = rb.write(chunk.data() + done, n - done);
				if (w == 0) { std::this_thread::yield(); }
				done += w;
			}
			next += n;
		}
		t1.join();
		t2.join();
		QVERIFY(ok1);
		QVERIFY(ok2);
	}
};

QTEST_GUILESS_MAIN(LocklessRingBufferTest)
#include "LocklessRingBufferTest.moc"
