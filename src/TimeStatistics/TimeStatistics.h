#pragma once

#define TS_VERSION "0.0.0"

#include <iostream>
#include <chrono>
#include <vector>
#include <algorithm>

namespace ts{

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = Clock::duration;
using Milliseconds = std::chrono::milliseconds;
using Seconds = std::chrono::seconds;

enum class TSFlag{
    TS_FLAG_SUCCESS = 0x0000,
    TS_FLAG_LESS_THAN = 0x0100,
    TS_FLAG_MORE_THAN = 0x0200
};

enum class StatisticalType{
    ST_TIME = 0,
    ST_TICK = 1
};

enum class CType{
    CT_NO = 0x0000,
    CT_YES = 0x0001
};
inline std::ostream& operator<<(std::ostream& os, const CType& ctype){
    switch(ctype){
    case CType::CT_NO:{
        os << "CT_NO";
        break;
    }
    case CType::CT_YES:{
        os << "CT_YES";
        break;
    }
    }
    return os;
}

struct TimeFrame{
    TimePoint _startTime;
    TimePoint _endTime;

    Duration getDuration() const {
        // If _endTime is not set(i.e., the timeframe is still ongoing), it returns zero.
        if(_endTime == TimePoint{}){
            return Duration{0};
        }
        return _endTime - _startTime;
    }
};

template <typename T>
class TimeStatistics{
public:
    TimeStatistics(StatisticalType st, size_t cycle, T threshold, size_t validPeriod = 0){
        
        this->_st = st;
        this->_cycle = cycle;
        this->_threshold = threshold;
        this->_validPeriod = validPeriod;

        this->_currentFrame = new TimeFrame();
    }

    ~TimeStatistics(){
        if(this->_currentFrame){
            delete this->_currentFrame;
        }
        this->_currentFrame = nullptr;
    }

    /// @brief Push new data.
    /// @param data new data.
    /// @return TSFlag
    TSFlag push(CType data);
    TSFlag push(T data);

    T getCumulants(){
        return this->_cumulants;
    }

private:
    TSFlag pushTick(T data);
    TSFlag pushTime(T data);

private:
    // Store completed time frames
    std::vector<TimeFrame> _completedFrames;
    // Store the currently occurring time frame(if it exists)
    TimeFrame* _currentFrame = nullptr;
    TimePoint _lastDataTime = TimePoint{};

    StatisticalType _st;
    size_t _cycle;
    T _threshold;
    size_t _validPeriod;

    T _cumulants;
};

template <typename T>
TSFlag TimeStatistics<T>::push(CType data){
    return data == CType::CT_YES ? this->push(1) : this->push(0);
}

template <typename T>
TSFlag TimeStatistics<T>::push(T data){

    TSFlag flag = TSFlag::TS_FLAG_SUCCESS;
    switch(this->_st){
    case StatisticalType::ST_TICK:{
        flag = this->pushTick(data);
        break;
    }
    case StatisticalType::ST_TIME:{
        flag = this->pushTime(data);
        break;
    }
    }

    return flag;
}

template <typename T>
TSFlag TimeStatistics<T>::pushTick(T data){

    TimePoint now = Clock::now();

    if(data){
        this->_completedFrames.push_back(TimeFrame{now, TimePoint{}});
    }

    TimePoint windowStartPoint = now - Milliseconds(this->_cycle);
    this->_completedFrames.erase(
        std::remove_if(this->_completedFrames.begin(), this->_completedFrames.end(),
            [&windowStartPoint](TimeFrame &frame){
                return frame._startTime < windowStartPoint;
            }),
        this->_completedFrames.end()
    );

    this->_cumulants = this->_completedFrames.size();

    if(this->_threshold > 0){
        if(this->_completedFrames.size() >= this->_threshold){
            // std::cout << "Trigger Count: " << this->_completedFrames.size() << std::endl;
            return TSFlag::TS_FLAG_MORE_THAN;
        }else{
            return TSFlag::TS_FLAG_LESS_THAN;
        }
    }

    return TSFlag::TS_FLAG_SUCCESS;
}

template <typename T>
TSFlag TimeStatistics<T>::pushTime(T data){

    TimePoint now = Clock::now();

    // --- 0. Data validity check ---
    if(this->_lastDataTime != TimePoint{}){
        Duration duration = now - this->_lastDataTime;
        // Timeout
        if(duration > Milliseconds(this->_validPeriod)){
            std::cout << "! Data delay warning ! Last Data Interval: " <<
                std::chrono::duration_cast<Milliseconds>(duration).count() << " ms" << std::endl;

            // Forcefully terminate the currently running time frame
            if(this->_currentFrame->_startTime != TimePoint{}){
                this->_currentFrame->_endTime = this->_lastDataTime;

                if(this->_currentFrame->getDuration() > Duration(0)){
                    this->_completedFrames.push_back(*this->_currentFrame);
                }

                this->_currentFrame->_startTime = TimePoint{};
                this->_currentFrame->_endTime = TimePoint{};
            }
        }
    }

    // --- 1. Process current data points and status updates ---
    if(data){
        // A. If the data > 0 and no time frame is currently in progress, then a new time frame begins.
        if(this->_currentFrame->_startTime == TimePoint{}){
            this->_currentFrame->_startTime = now;
            // end_time remains unset (TimePoint{})
        }
    }else{
        // B. If the data returns to 0 and a time frame is currently in progress, then terminate that time frame.
        if(this->_currentFrame->_startTime != TimePoint{}){
            this->_currentFrame->_endTime = now;

            if(this->_currentFrame->getDuration() > Duration(0)){
                this->_completedFrames.push_back(*this->_currentFrame);
            }

            // Reset current time frame to a new empty frame
            this->_currentFrame->_startTime = TimePoint{};
            this->_currentFrame->_endTime = TimePoint{};
        }
    }

    this->_lastDataTime = now;

    // --- 2. Clean up expired frames (sliding window) ---
    TimePoint windowStartPoint = now - Milliseconds(this->_cycle);

    // Remove all frames whose end time is earlier than windowStartPoint
    this->_completedFrames.erase(
        std::remove_if(this->_completedFrames.begin(), this->_completedFrames.end(),
            [&windowStartPoint](const TimeFrame& frame){
                return frame._endTime < windowStartPoint;
            }),
        this->_completedFrames.end()
    );

    // --- 3. Calculate the cumulative time and make a judgement ---
    Duration totalTriggerTime = Duration(0);

    // Accumulate the time of completed frames.
    for(const auto& frame : this->_completedFrames){
        TimePoint effectiveStart = std::max(frame._startTime, windowStartPoint);
        TimePoint effectiveEnd = std::min(frame._endTime, now);

        if(effectiveEnd > effectiveStart){
            totalTriggerTime += (effectiveEnd - effectiveStart);
        }
    }

    // Accumulate the time of the currently running frame(if it's within the window);
    if(this->_currentFrame->_startTime != TimePoint{}){
        TimePoint effectiveStart = std::max(this->_currentFrame->_startTime, windowStartPoint);
        // The end time of the current segment is now.
        if(now > effectiveStart){
            totalTriggerTime += (now - effectiveStart);
        }
    }

    this->_cumulants = std::chrono::duration_cast<Milliseconds>(totalTriggerTime).count();

    if(this->_threshold > 0)
        if(totalTriggerTime >= Milliseconds(this->_threshold)){
            // std::cout << "cumulative time: " << std::chrono::duration_cast<Milliseconds>(totalTriggerTime).count() << " ms" << std::endl;
            return TSFlag::TS_FLAG_MORE_THAN;
        }else{
            return TSFlag::TS_FLAG_LESS_THAN;
        }

    return TSFlag::TS_FLAG_SUCCESS;
}

} // namespace ts