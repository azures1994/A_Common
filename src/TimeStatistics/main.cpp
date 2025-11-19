#include <iostream>
#include <thread>

#include "example1_AccelTimeAccumulator.h"
int test_example1_AccelTimeAccumulator(){
    AccelTimeAccumulator accumulator;
    
    // Simulate a data stream (lasting 5 seconds)
    for (int i = 0; i < 50; ++i) { 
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
        }

        // Simulated data acquisition: every 100ms(meeting the <100ms refresh constraint)
        std::this_thread::sleep_for(Milliseconds(100)); 
        
        accumulator.process_data(accel_data);
    }
    
    std::cout << "\nSimulate End.\n";
    return 0;
}

int main(int argc, char* argv[]){

    printf("****** %s ******\n", PROJECT_NAME);

    test_example1_AccelTimeAccumulator();

    return 0;
}