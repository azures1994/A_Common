#include <iostream>
#include <thread>

#include "example1_AccelTimeAccumulator.h"
#include "TimeStatistics.h"
int test_example1_AccelTimeAccumulator(){
    AccelTimeAccumulator accumulator;
    
    // Simulate a data stream (lasting 5 seconds)
    for (int i = 0; i < 500; ++i) { 
        double accel_data = 0.0;
        
        // Simulate the first rapid deceleration: lasting 1.5 seconds(from i = 5 to i = 20)
        if (i >= 5 && i <= 20) { 
            accel_data = 3.0; 
            printf("accel_data: %.2f\n", accel_data);
        }
        // Simulate the second rapid deceleration: lasting 1.0 seconds(from i = 30 to i = 40)
        else if (i >= 30 && i <= 40) { 
            accel_data = 3.5;
            printf("accel_data: %.2f\n", accel_data);
        }else if (i >= 200 && i <= 210){
            accel_data = 4.0;
            printf("accel_data: %.2f\n", accel_data);
        }else if(i >= 220 && i <= 240){
            accel_data = 3.5;
            printf("accel_data: %.2f\n", accel_data);
        }

        // Simulated data acquisition: every 100ms(meeting the <100ms refresh constraint)
        std::this_thread::sleep_for(Milliseconds(90)); 
        
        accumulator.process_data(accel_data);
    }
    
    std::cout << "\nSimulate End.\n";
    return 0;
}

int test_TimeStatistics_time(){

    ts::TimeStatistics<int>* ts = new ts::TimeStatistics<int>(ts::StatisticalType::ST_TIME, 3000, 2000, 100);

    
    // Simulate a data stream (lasting 5 seconds)
    for (int i = 0; i < 500; ++i) { 
        ts::CType data = ts::CType::CT_NO;
        
        // Simulate the first rapid deceleration: lasting 1.5 seconds(from i = 5 to i = 20)
        if (i >= 5 && i <= 20) { 
            data = ts::CType::CT_YES; 
        }
        // Simulate the second rapid deceleration: lasting 1.0 seconds(from i = 30 to i = 40)
        else if (i >= 30 && i <= 40) { 
            data = ts::CType::CT_YES;
        }else if (i >= 200 && i <= 210){
            data = ts::CType::CT_YES;
        }else if(i >= 220 && i <= 240){
            data = ts::CType::CT_YES;
        }

        // printf("data: %d\n", int(data));
        std::cout << "data: " << data << std::endl;

        // Simulated data acquisition: every 100ms(meeting the <100ms refresh constraint)
        std::this_thread::sleep_for(Milliseconds(90)); 
        
        ts::TSFlag flag = ts->push(data);
        int cumulants = ts->getCumulants();
        std::cout << "cumulants: " << cumulants << std::endl;
        switch(flag){
        case ts::TSFlag::TS_FLAG_SUCCESS:{
            break;
        }
        case ts::TSFlag::TS_FLAG_LESS_THAN:{
            break;
        }
        case ts::TSFlag::TS_FLAG_MORE_THAN:{
            printf("The event was triggered!\n");
            break;
        }
        }
    }
    
    std::cout << "\nSimulate End.\n";

    if(ts){
        delete ts;
    }
    ts = nullptr;

    return 0;
}

int test_TimeStatistics_tick(){

    ts::TimeStatistics<int>* ts = new ts::TimeStatistics<int>(ts::StatisticalType::ST_TICK, 10000, 0);

    for(int i = 0; i < 200; i++){

        ts::CType data = ts::CType::CT_NO;
        
        if(i >= 20 && i <= 25){
            data = ts::CType::CT_YES;
        }else if(i >= 50 && i <= 65){
            data = ts::CType::CT_YES;
        }

        std::cout << "index: " << i << ", data: " << data << std::endl;

        ts::TSFlag flag = ts->push(data);
        int cumulants = ts->getCumulants();
        std::cout << "cumulants: " << cumulants << std::endl;
        switch(flag){
        case ts::TSFlag::TS_FLAG_SUCCESS:{
            break;
        }
        case ts::TSFlag::TS_FLAG_LESS_THAN:{
            break;
        }
        case ts::TSFlag::TS_FLAG_MORE_THAN:{
            printf("The event was triggered!\n");
            break;
        }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if(ts){
        delete ts;
    }
    ts = nullptr;

    return 0;
}

int main(int argc, char* argv[]){

    printf("****** %s ******\n", PROJECT_NAME);

    // test_example1_AccelTimeAccumulator();

    // test_TimeStatistics_time();

    test_TimeStatistics_tick();

    return 0;
}