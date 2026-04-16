/**
 * @file interrupts.cpp
 * @author Sasisekhar Govind
 * @brief template main.cpp file for Assignment 3 Part 1 of SYSC4001
 * 
 */

#include<interrupts_student1_student2.hpp>

void FCFS(std::vector<PCB> &ready_queue) {
    std::sort( 
                ready_queue.begin(),
                ready_queue.end(),
                []( const PCB &first, const PCB &second ){
                    return (first.arrival_time > second.arrival_time); 
                } 
            );
}

std::tuple<std::string /* add std::string for bonus mark */ > run_simulation(std::vector<PCB> list_processes) {

    std::vector<PCB> ready_queue;   //The ready queue of processes
    std::vector<PCB> wait_queue;    //The wait queue of processes
    std::vector<PCB> job_list;      //A list to keep track of all the processes. This is similar
                                    //to the "Process, Arrival time, Burst time" table that you
                                    //see in questions. You don't need to use it, I put it here
                                    //to make the code easier :).

    unsigned int current_time = 0;
    PCB running;

    //Initialize an empty running process
    idle_CPU(running);

    std::string execution_status;

    //make the output table (the header row)
    execution_status = print_exec_header();

    //Loop while till there are no ready or waiting processes.
    //This is the main reason I have job_list, you don't have to use it.
    while(!all_process_terminated(job_list) || job_list.empty()) {

        //Inside this loop, there are three things you must do:
        // 1) Populate the ready queue with processes as they arrive
        // 2) Manage the wait queue
        // 3) Schedule processes from the ready queue

        //Population of ready queue is given to you as an example.
        //Go through the list of proceeses
        for(auto &process : list_processes) {
            if(process.arrival_time == current_time) {//check if the AT = current time
                //if so, assign memory and put the process into the ready queue
                assign_memory(process);

                process.state = READY;  //Set the process state to READY
                ready_queue.push_back(process); //Add the process to the ready queue
                job_list.push_back(process); //Add it to the list of processes

                execution_status += print_exec_status(current_time, process.PID, NEW, READY);
            }
        }

        ///////////////////////MANAGE WAIT QUEUE/////////////////////////
        //This mainly involves keeping track of how long a process must remain in the ready queue

        // EP_RR constants
        const unsigned int TIME_QUANTUM = 100;

        // I/O completion tracking, memory-wait handling, RR quantum tracking
        static std::vector<std::pair<int, unsigned int>> io_done_at; // (PID, io completion time)
        static std::vector<PCB> mem_wait_queue;                      // processes waiting for memory
        static unsigned int rr_slice_used = 0;                        // ms used in current time slice

        // move any "ready" processes that have NO memory into mem_wait_queue
        for (auto it = ready_queue.begin(); it != ready_queue.end(); ) {
            if (it->partition_number == -1) {
                PCB p = *it;

                // template forces NEW->READY even if memory fails; correct the trace once detected.
                if (p.state == READY) {
                    execution_status += print_exec_status(current_time, p.PID, READY, NOT_ASSIGNED);
                }

                p.state = NOT_ASSIGNED;
                sync_queue(job_list, p);
                mem_wait_queue.push_back(p);
                it = ready_queue.erase(it);
            } else {
                ++it;
            }
        }

        // try to assign memory to processes waiting for memory (FCFS order)
        for (auto it = mem_wait_queue.begin(); it != mem_wait_queue.end(); ) {
            PCB p = *it;
            if (assign_memory(p)) {
                execution_status += print_exec_status(current_time, p.PID, NOT_ASSIGNED, READY);
                p.state = READY;
                ready_queue.push_back(p);
                sync_queue(job_list, p);
                it = mem_wait_queue.erase(it);
            } else {
                ++it;
            }
        }

        // move I/O-complete processes WAITING -> READY
        for (auto it = wait_queue.begin(); it != wait_queue.end(); ) {
            PCB p = *it;

            unsigned int done_time = 0;
            bool found = false;
            for (const auto &kv : io_done_at) {
                if (kv.first == p.PID) { done_time = kv.second; found = true; break; }
            }

            if (found && current_time >= done_time) {
                execution_status += print_exec_status(current_time, p.PID, WAITING, READY);
                p.state = READY;
                ready_queue.push_back(p);
                sync_queue(job_list, p);

                // remove PID from io_done_at
                for (auto dit = io_done_at.begin(); dit != io_done_at.end(); ++dit) {
                    if (dit->first == p.PID) { io_done_at.erase(dit); break; }
                }

                it = wait_queue.erase(it);
            } else {
                ++it;
            }
        }


        /////////////////////////////////////////////////////////////////

        //////////////////////////SCHEDULER//////////////////////////////
        // EP_RR = "External Priorities + preemption + 100ms timeout in RR fashion".
        // Keep ready_queue ordered so that "best candidate" ends up at back()
        auto ep_sort = [&](){
            std::sort(
                ready_queue.begin(),
                ready_queue.end(),
                [](const PCB &a, const PCB &b){
                    // smaller PID = higher priority; sort descending so smallest PID is at back
                    if (a.PID != b.PID) return a.PID > b.PID;
                    // tie-break by arrival so older is at back
                    return a.arrival_time > b.arrival_time;
                }
            );
        };

        ep_sort();

        // priority preemption: if CPU running and a READY process has higher priority, preempt now
        if (running.PID != -1 && running.state == RUNNING && !ready_queue.empty()) {
            PCB top = ready_queue.back(); // highest priority under our ordering
            if (top.PID < running.PID) {  // higher priority (smaller PID)
                execution_status += print_exec_status(current_time, running.PID, RUNNING, READY);

                running.state = READY;
                sync_queue(job_list, running);
                ready_queue.push_back(running);

                idle_CPU(running);
                rr_slice_used = 0;

                ep_sort(); // resort after push
            }
        }

        // dispatch if CPU idle
        if (running.PID == -1) {
            if (!ready_queue.empty()) {
                PCB next = ready_queue.back();
                ready_queue.pop_back();

                execution_status += print_exec_status(current_time, next.PID, READY, RUNNING);

                if (next.start_time == -1) next.start_time = (int)current_time;
                next.state = RUNNING;

                running = next;
                rr_slice_used = 0;
                sync_queue(job_list, running);
            }
        }

        // execute 1ms for running process
        if (running.PID != -1 && running.state == RUNNING) {

            if (running.remaining_time > 0) {
                running.remaining_time -= 1;
            }
            rr_slice_used += 1;

            unsigned int event_time = current_time + 1;

            // terminate
            if (running.remaining_time == 0) {
                execution_status += print_exec_status(event_time, running.PID, RUNNING, TERMINATED);
                terminate_process(running, job_list);
                idle_CPU(running);
                rr_slice_used = 0;
            } else {
                // I/O request
                unsigned int cpu_executed = running.processing_time - running.remaining_time;

                if (running.io_freq > 0 && cpu_executed > 0 && (cpu_executed % running.io_freq == 0)) {

                    execution_status += print_exec_status(event_time, running.PID, RUNNING, WAITING);

                    running.state = WAITING;
                    sync_queue(job_list, running);
                    wait_queue.push_back(running);

                    // register completion time (I/O starts immediately)
                    for (auto it = io_done_at.begin(); it != io_done_at.end(); ++it) {
                        if (it->first == running.PID) { io_done_at.erase(it); break; }
                    }
                    io_done_at.push_back({running.PID, event_time + running.io_duration});

                    idle_CPU(running);
                    rr_slice_used = 0;
                } else {
                    // quantum expiration applies ONLY within same priority class.
                    // If there exists READY process with same priority (same PID rule here => same priority),
                    // do RR rotation on timeout.
                    bool same_priority_waiting = false;
                    for (const auto &p : ready_queue) {
                        if (p.PID == running.PID) { same_priority_waiting = true; break; }
                    }

                    if (rr_slice_used >= TIME_QUANTUM && same_priority_waiting) {
                        execution_status += print_exec_status(event_time, running.PID, RUNNING, READY);

                        running.state = READY;
                        sync_queue(job_list, running);
                        ready_queue.push_back(running);

                        idle_CPU(running);
                        rr_slice_used = 0;

                        ep_sort();
                    } else {
                        // keep running
                        sync_queue(job_list, running);
                    }
                }
            }
        }

        // advance simulated time by 1ms
        current_time += 1;

        /////////////////////////////////////////////////////////////////

    }
    
    //Close the output table
    execution_status += print_exec_footer();

    return std::make_tuple(execution_status);
}


int main(int argc, char** argv) {

    //Get the input file from the user
    if(argc != 2) {
        std::cout << "ERROR!\nExpected 1 argument, received " << argc - 1 << std::endl;
        std::cout << "To run the program, do: ./interrutps <your_input_file.txt>" << std::endl;
        return -1;
    }

    //Open the input file
    auto file_name = argv[1];
    std::ifstream input_file;
    input_file.open(file_name);

    //Ensure that the file actually opens
    if (!input_file.is_open()) {
        std::cerr << "Error: Unable to open file: " << file_name << std::endl;
        return -1;
    }

    //Parse the entire input file and populate a vector of PCBs.
    //To do so, the add_process() helper function is used (see include file).
    std::string line;
    std::vector<PCB> list_process;
    while(std::getline(input_file, line)) {
        auto input_tokens = split_delim(line, ", ");
        auto new_process = add_process(input_tokens);
        list_process.push_back(new_process);
    }
    input_file.close();

    //With the list of processes, run the simulation
    auto [exec] = run_simulation(list_process);

    write_output(exec, "execution.txt");

    return 0;
}