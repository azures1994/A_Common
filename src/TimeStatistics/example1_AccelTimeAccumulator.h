#pragma once

#include <iostream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <cmath>

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = Clock::duration;
using Milliseconds = std::chrono::milliseconds;
using Seconds = std::chrono::seconds;

// Define a structure to store a continuous sequence of high acceleration events
struct HighAccelSegment {
    TimePoint start_time;
    TimePoint end_time;
    
    // Calculate the duration of the high acceleration segment
    Duration get_duration() const {
        // If end_time is not set(i.e., the event is still ongoing), it returns zero.
        if (end_time == TimePoint{}) {
            return Duration(0); 
        }
        return end_time - start_time;
    }
};

// This class is responsible for processing new acceleration data, managing the sliding window, and calculating cumulative time.
class AccelTimeAccumulator {
private:
    // Store completed high-acceleration time segments
    std::vector<HighAccelSegment> completed_segments;
    TimePoint last_data_time = TimePoint{}; // Record the timestamp when the last data arrived.
    
    // Store the currently occurring high-acceleration segment(if it exists)
    HighAccelSegment* current_segment = nullptr;
    
    // Threshold definitions
    const double ACCEL_THRESHOLD = 2.78; // m/s^2
    const Seconds WINDOW_SIZE = Seconds(3);
    const Seconds DURATION_THRESHOLD = Seconds(2);
    // Acceleration refresh time constraint(100ms)
    const Milliseconds DATA_INTERVAL_MAX = Milliseconds(100);

public:
    AccelTimeAccumulator() : current_segment(new HighAccelSegment()) {}
    ~AccelTimeAccumulator() { delete current_segment; }

    /**
     * @brief Process new acceleration data points
     * @param acceleration the vehicle's current braking acceleration value.
     */
    void process_data(double acceleration) {
        TimePoint now = Clock::now();

        // --- 0. Data validity check ---
        if(last_data_time != TimePoint{}){
            Duration time_since_last_data = now - last_data_time;

            if(time_since_last_data > DATA_INTERVAL_MAX){
                std::cout << "! Data delay warning ! Last Data Interval:" << 
                    std::chrono::duration_cast<Milliseconds>(time_since_last_data).count() << " ms\n";

                // Forcefully terminate the currently running high-acceleration segment
                // Because of the long-time data interruption, we cannot be certain whether the acceleration remained high during that period.
                if(current_segment->start_time != TimePoint{}){
                    // Set the end time of the current segment to the time of the last valid data.
                    current_segment->end_time = last_data_time;
                    
                    if(current_segment->get_duration() > Duration(0)){
                        completed_segments.push_back(*current_segment);
                    }

                    current_segment->start_time = TimePoint{};
                    current_segment->end_time = TimePoint{};
                }
            }
        }

        // --- 1. Process current data points and status updates ---
        
        bool is_high_accel = std::abs(acceleration) >= ACCEL_THRESHOLD;

        if (is_high_accel) {
            // A. If the acceleration is high and no segment is currently in progress, then a new segment begins.
            if (current_segment->start_time == TimePoint{}) {
                current_segment->start_time = now;
                // end_time remains unset (TimePoint{})
            }
            // If it's already in progress, simply update the status; no further action is needed(the fragment is still ongoing).
        } else {
            // B. If the acceleration returns to normal and a segment is currently in progress, the terminate that segment.
            if (current_segment->start_time != TimePoint{}) {
                current_segment->end_time = now;
                
                // Add the completed segment to the list
                if (current_segment->get_duration() > Duration(0)) {
                    completed_segments.push_back(*current_segment);
                }
                
                // Reset current_segment to a new empty segment
                current_segment->start_time = TimePoint{};
                current_segment->end_time = TimePoint{};
            }
        }
        
        // Update last_data_time
        last_data_time = now;

        // --- 2. Clean up expired clips (sliding window) ---
        TimePoint window_start = now - WINDOW_SIZE;

        // Remove all segments whose end_time is earlier than (current time - 3 seconds).
        completed_segments.erase(
            std::remove_if(completed_segments.begin(), completed_segments.end(), 
                            [&window_start](const HighAccelSegment& segment) {
                                // Note: Using start_time for this judgment is more rigorous.
                                // However, end_time < window_start better reflects the semantics of "the fragment has completely left the window".
                                return segment.end_time < window_start;
                            }),
            completed_segments.end());

        // --- 3. Calculate the cumulative time and make a judgement ---
        
        Duration total_accel_duration = Duration(0);

        // Accumulate the time of completed segments.
        for (const auto& segment : completed_segments) {
            // Calculate the duration of overlap between the fragment and the current window
            // The maximum value between the fragment start time and the window start time is taken.
            TimePoint effective_start = std::max(segment.start_time, window_start);
            // The minimum value between the fragment end time and the current time
            TimePoint effective_end = std::min(segment.end_time, now);
            
            // The duration of calculated only if effective_end > effective_start
            if (effective_end > effective_start) {
                total_accel_duration += (effective_end - effective_start);
            }
        }

        // Accumulate the time of the currently running segment(if it's within the window).
        if (current_segment->start_time != TimePoint{}) {
            TimePoint effective_start = std::max(current_segment->start_time, window_start);
            // The end time of the current segment is now.
            if (now > effective_start) {
                total_accel_duration += (now - effective_start);
            }
        }
        
        // --- 4. Trigger alarm ---
        
        if (total_accel_duration >= DURATION_THRESHOLD) {
            std::cout << "!!!!! Warning: Rapid acceleration/deceleration!\n";
            std::cout << "High Acceleration cumulative time within 3 seconds: " 
                        << std::chrono::duration_cast<Milliseconds>(total_accel_duration).count() 
                        << " ms\n";
        }
    }
};