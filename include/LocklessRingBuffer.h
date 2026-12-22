/*
 * LocklessRingBuffer.h - realtime-safe, thread-safe multi-reader ring buffer
 *
 * Copyright (c) 2019 Martin Pavelek <he29/dot/HS/at/gmail/dot/com>
 *
 * The algorithm (half-buffer "readers left" counting) is the one of the
 * "ringbuffer" library by Johannes Lorenz, Copyright (C) 2014-2020,
 * which LMMS used as a git submodule (src/3rdparty/ringbuffer), licensed
 * under the GNU General Public License version 3 or later. This file is a
 * reimplementation of that library inside LMMS with the C++ standard
 * library only, so it is distributed under the GNU GPL version 3 or later.
 * Qt port portions Copyright (c) 2026 Forrest Cowcat: the library and the
 * wrapper around it were replaced by this native implementation --
 * requested by Forrest Cowcat.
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

#ifndef LMMS_LOCKLESS_RING_BUFFER_H
#define LMMS_LOCKLESS_RING_BUFFER_H

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

#include <QMutex>
#include <QWaitCondition>

#if __has_include(<sys/mman.h>) && !defined(__HAIKU__)
#	include <sys/mman.h>
#	define LMMS_LOCKLESS_RING_BUFFER_MLOCK 1
#endif

namespace lmms
{

template<class T>
class LocklessRingBufferReader;

//! A realtime-safe and thread-safe ring buffer with one writer and any number of readers.
//! Readers register in their constructor (not thread-safe, do it before realtime use) and
//! each reads every object written. The buffer holds 2^n objects; the writer may always
//! write capacity() = 2^(n-1) objects once all readers have caught up.
template<class T>
class LocklessRingBuffer
{
	friend class LocklessRingBufferReader<T>;
public:
	explicit LocklessRingBuffer(std::size_t sz) :
		m_size(calcSize(sz)),
		m_sizeMask(m_size - 1),
		m_buffer(std::make_unique<T[]>(m_size)) // value-initialised: touches every page before realtime use
	{
	}
	~LocklessRingBuffer() { munlock(); }

	LocklessRingBuffer(const LocklessRingBuffer&) = delete;
	LocklessRingBuffer& operator=(const LocklessRingBuffer&) = delete;

	//! number of objects that can be written once all readers are up to date
	std::size_t capacity() const { return m_size >> 1; }
	//! number of objects that can be written at least, right now
	std::size_t free() const
	{
		return writeSpace(m_writePos.load(std::memory_order_acquire), m_readersLeft.load(std::memory_order_acquire));
	}

	void wakeAll() { m_notifier.wakeAll(); }

	//! writes min(cnt, free()) objects of src; returns how many were written
	std::size_t write(const T* src, std::size_t cnt, bool notify = false)
	{
		std::size_t w = m_writePos.load(std::memory_order_acquire);
		const std::size_t readersLeft = m_readersLeft.load(std::memory_order_acquire);

		const std::size_t toWrite = std::min(cnt, writeSpace(w, readersLeft));
		// first part up to the end of the buffer, the rest from the start; written so that the compiler
		// can see n1 + n2 == toWrite <= cnt (GCC 13 -Warray-bounds otherwise)
		const std::size_t n1 = std::min(toWrite, m_size - w);
		const std::size_t n2 = toWrite - n1;

		// crossing into the other half of the buffer: every reader has to leave the half we enter
		if ((w ^ ((w + toWrite) & m_sizeMask)) & (m_size >> 1))
		{
			if (readersLeft != 0) { throw std::logic_error{"LocklessRingBuffer: readers left in the half being entered"}; }
			m_readersLeft.store(m_numReaders, std::memory_order_release);
		}

		std::copy_n(src, n1, m_buffer.get() + w);
		w = (w + n1) & m_sizeMask;
		m_writePos.store(w, std::memory_order_release); // readers can already see the first part
		if (n2)
		{
			std::copy_n(src + n1, n2, m_buffer.get() + w);
			w = (w + n2) & m_sizeMask;
			m_writePos.store(w, std::memory_order_release);
		}

		// Let all waiting readers know new data are available.
		if (notify) { m_notifier.wakeAll(); }
		return toWrite;
	}

	//! tries to lock the buffer in memory (POSIX mlock); returns whether it is locked
	bool mlock()
	{
#ifdef LMMS_LOCKLESS_RING_BUFFER_MLOCK
		if (!m_mlocked && ::mlock(m_buffer.get(), m_size * sizeof(T)) == 0) { m_mlocked = true; }
#endif
		return m_mlocked;
	}

private:
	static std::size_t calcSize(std::size_t sz)
	{
		std::size_t powerOfTwo = 1;
		while ((static_cast<std::size_t>(1) << powerOfTwo) < sz) { ++powerOfTwo; }
		return static_cast<std::size_t>(1) << powerOfTwo;
	}

	std::size_t writeSpace(std::size_t w, std::size_t readersLeft) const
	{
		return ((m_sizeMask - w) & (m_sizeMask >> 1)) // up to the next half
			+ (readersLeft == 0 ? (m_size >> 1) : 0); // plus the next half when no reader is in it
	}

	void munlock()
	{
#ifdef LMMS_LOCKLESS_RING_BUFFER_MLOCK
		if (m_mlocked && ::munlock(m_buffer.get(), m_size * sizeof(T)) == 0) { m_mlocked = false; }
#endif
	}

	const std::size_t m_size; //!< 2^n
	const std::size_t m_sizeMask; //!< m_size - 1
	std::unique_ptr<T[]> m_buffer;
	std::atomic<std::size_t> m_writePos{0}; //!< writer at m_buffer[m_writePos]
	std::atomic<std::size_t> m_readersLeft{0}; //!< readers still in the previous buffer half
	std::size_t m_numReaders = 0; //!< set while readers register, constant afterwards
	bool m_mlocked = false;
	QWaitCondition m_notifier;
};


//! Reader for a LocklessRingBuffer. Each reader sees every object written after it was created.
template<class T>
class LocklessRingBufferReader
{
public:
	//! a range of readable objects; the reader moves past them when the sequence is destroyed
	class ReadSequence
	{
	public:
		ReadSequence(LocklessRingBufferReader* reader, std::size_t range) : m_reader(reader), m_range(range) {}
		ReadSequence(const ReadSequence&) = delete;
		ReadSequence(ReadSequence&& other) noexcept :
			m_reader(std::exchange(other.m_reader, nullptr)), m_range(other.m_range) {}
		~ReadSequence() { if (m_reader) { m_reader->advance(m_range); } }

		const T& operator[](std::size_t idx) const
		{
			return m_reader->m_buffer[(m_reader->m_readPos + idx) & m_reader->m_ref->m_sizeMask];
		}
		std::size_t size() const { return m_range; }

		//! copies the first @a count objects of the sequence; false if it holds fewer
		bool copy(T* dest, std::size_t count) const
		{
			if (count > m_range) { return false; }
			for (std::size_t i = 0; i < count; ++i) { dest[i] = (*this)[i]; }
			return true;
		}

	private:
		LocklessRingBufferReader* m_reader;
		std::size_t m_range;
	};

	//! registers at the buffer; not thread-safe
	explicit LocklessRingBufferReader(LocklessRingBuffer<T>& rb) :
		m_ref(&rb),
		m_buffer(rb.m_buffer.get())
	{
		++rb.m_numReaders;
	}

	//! number of objects that can be read at least
	std::size_t read_space() const
	{
		const std::size_t w = m_ref->m_writePos.load(std::memory_order_acquire);
		return w > m_readPos ? w - m_readPos : (w - m_readPos + m_ref->m_size) & m_ref->m_sizeMask;
	}
	bool empty() const { return read_space() == 0; }

	//! reads min(range, read_space()) objects
	ReadSequence read_max(std::size_t range = std::numeric_limits<std::size_t>::max())
	{
		return ReadSequence(this, std::min(read_space(), range));
	}
	//! reads range objects if that many are readable, otherwise none
	ReadSequence read(std::size_t range)
	{
		return ReadSequence(this, read_space() >= range ? range : 0);
	}

	void waitForData()
	{
		QMutex lock;
		lock.lock();
		m_ref->m_notifier.wait(&lock);
		lock.unlock();
	}

private:
	void advance(std::size_t range)
	{
		const std::size_t oldPos = m_readPos;
		m_readPos = (m_readPos + range) & m_ref->m_sizeMask;
		// left the half we were in: one reader less there
		if ((m_readPos ^ oldPos) & (m_ref->m_size >> 1))
		{
			m_ref->m_readersLeft.fetch_sub(1, std::memory_order_acq_rel);
		}
	}

	LocklessRingBuffer<T>* m_ref;
	const T* m_buffer;
	std::size_t m_readPos = 0; //!< reader at m_buffer[m_readPos]
};


} // namespace lmms

#endif // LMMS_LOCKLESS_RING_BUFFER_H
