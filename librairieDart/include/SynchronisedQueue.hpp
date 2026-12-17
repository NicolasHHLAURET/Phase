/*
 * SynchronisedQueue.hpp
 *
 *  Created on: Aug 5, 2015
 *      Author: yint
 */

#ifndef INCLUDE_CLASSES_MONTECARLO_SYNCHRONISEDQUEUE_HPP_
#define INCLUDE_CLASSES_MONTECARLO_SYNCHRONISEDQUEUE_HPP_

#include <mutex>
#include <condition_variable>
#include <fstream>
#include <queue>

#include <memory>
using namespace std;

template<typename T>
class SynchronisedQueue {
private:
	std::queue<T> m_queue;
	std::mutex m_mutex;
	std::condition_variable m_cond;

public:
	void enqueue(T const& data) {
		std::unique_lock<std::mutex> lock(m_mutex);
		m_queue.push(data);
		m_cond.notify_one();
	}
	T dequeue() {
		std::unique_lock<std::mutex> lock(m_mutex);
		while (m_queue.size() == 0)
			m_cond.wait(lock);
		T result = m_queue.front();
		m_queue.pop();
		return result;
	}
	unsigned int getSize() {
		return m_queue.size();
	}
};

#endif /* INCLUDE_CLASSES_MONTECARLO_SYNCHRONISEDQUEUE_HPP_ */
