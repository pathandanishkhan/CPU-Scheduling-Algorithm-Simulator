
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <iomanip>
#include <string>
#include <limits>

using namespace std;

// ================= PROCESS STRUCTURE =================

struct Process {
    int pid;
    int arrival;
    int burst;
    int priority;

    int remaining;
    int completion = 0;
    int turnaround = 0;
    int waiting = 0;
    int response = -1;
};

// ================= GANTT CHART STRUCTURE =================

struct Segment {
    int pid;       // -1 means CPU idle
    int start;
    int end;
};

// ================= RESULT STRUCTURE =================

struct Result {
    string algorithm;
    vector<Process> processes;
    vector<Segment> gantt;

    double avgWaiting = 0;
    double avgTurnaround = 0;
    double avgResponse = 0;
};

// ================= SCHEDULER CLASS =================

class CPUScheduler {

private:

    vector<Process> original;

    // Reset process data before each simulation
    void reset(Result &r) {

        r.gantt.clear();

        for (auto &p : r.processes) {
            p.remaining = p.burst;
            p.completion = 0;
            p.turnaround = 0;
            p.waiting = 0;
            p.response = -1;
        }
    }

    // Add Gantt chart segment
    void addSegment(Result &r, int pid, int start, int end) {

        if (start >= end)
            return;

        // Merge consecutive execution of same process
        if (!r.gantt.empty() &&
            r.gantt.back().pid == pid &&
            r.gantt.back().end == start) {

            r.gantt.back().end = end;
        }
        else {
            r.gantt.push_back({pid, start, end});
        }
    }

    // Calculate performance metrics
    void calculateMetrics(Result &r) {

        double totalWT = 0;
        double totalTAT = 0;
        double totalRT = 0;

        for (auto &p : r.processes) {

            p.turnaround = p.completion - p.arrival;

            p.waiting = p.turnaround - p.burst;

            totalWT += p.waiting;
            totalTAT += p.turnaround;
            totalRT += p.response;
        }

        int n = r.processes.size();

        r.avgWaiting = totalWT / n;
        r.avgTurnaround = totalTAT / n;
        r.avgResponse = totalRT / n;
    }

    // Execute one complete process
    void execute(Result &r, int index, int &time) {

        Process &p = r.processes[index];

        if (time < p.arrival) {

            addSegment(r, -1, time, p.arrival);

            time = p.arrival;
        }

        p.response = time - p.arrival;

        int start = time;

        time += p.burst;

        addSegment(r, p.pid, start, time);

        p.completion = time;
    }

    // Generic non-preemptive scheduler
    Result nonPreemptive(string algorithm) {

        Result r;

        r.algorithm = algorithm;
        r.processes = original;

        reset(r);

        int n = r.processes.size();

        vector<bool> completed(n, false);

        int finished = 0;
        int time = 0;

        while (finished < n) {

            int selected = -1;

            for (int i = 0; i < n; i++) {

                Process &p = r.processes[i];

                if (completed[i] || p.arrival > time)
                    continue;

                if (selected == -1) {
                    selected = i;
                    continue;
                }

                Process &current = r.processes[selected];

                bool better = false;

                if (algorithm == "FCFS") {

                    better = p.arrival < current.arrival ||
                        (p.arrival == current.arrival &&
                         p.pid < current.pid);
                }

                else if (algorithm == "SJF") {

                    better = p.burst < current.burst ||
                        (p.burst == current.burst &&
                         p.arrival < current.arrival);
                }

                else if (algorithm == "Priority") {

                    better = p.priority < current.priority ||
                        (p.priority == current.priority &&
                         p.arrival < current.arrival);
                }

                if (better)
                    selected = i;
            }

            // No process available
            if (selected == -1) {

                int nextArrival = numeric_limits<int>::max();

                for (int i = 0; i < n; i++) {

                    if (!completed[i]) {
                        nextArrival = min(
                            nextArrival,
                            r.processes[i].arrival
                        );
                    }
                }

                addSegment(r, -1, time, nextArrival);

                time = nextArrival;

                continue;
            }

            execute(r, selected, time);

            completed[selected] = true;

            finished++;
        }

        calculateMetrics(r);

        return r;
    }

public:

    // Add processes
    void addProcess(int pid, int arrival,
                    int burst, int priority) {

        original.push_back({
            pid, arrival, burst, priority, burst
        });
    }

    // Display process information
    void displayProcesses() {

        cout << "\n========== PROCESS INFORMATION ==========\n";

        cout << left
             << setw(10) << "PID"
             << setw(15) << "Arrival"
             << setw(15) << "Burst"
             << setw(15) << "Priority" << "\n";

        cout << string(55, '-') << "\n";

        for (const auto &p : original) {

            cout << left
                 << setw(10) << ("P" + to_string(p.pid))
                 << setw(15) << p.arrival
                 << setw(15) << p.burst
                 << setw(15) << p.priority
                 << "\n";
        }
    }

    // ================= FCFS =================

    Result FCFS() {

        return nonPreemptive("FCFS");
    }

    // ================= SJF =================

    Result SJF() {

        return nonPreemptive("SJF");
    }

    // ================= PRIORITY =================

    Result PriorityScheduling() {

        return nonPreemptive("Priority");
    }

    // ================= ROUND ROBIN =================

    Result RoundRobin(int quantum) {

        Result r;

        r.algorithm = "Round Robin";

        r.processes = original;

        reset(r);

        int n = r.processes.size();

        vector<int> order(n);

        for (int i = 0; i < n; i++)
            order[i] = i;

        // Sort by arrival time
        stable_sort(order.begin(), order.end(),
            [&](int a, int b) {

                return r.processes[a].arrival <
                       r.processes[b].arrival;
            });

        queue<int> ready;

        int time = 0;
        int next = 0;
        int finished = 0;

        while (finished < n) {

            // Add arrived processes
            while (next < n &&
                   r.processes[order[next]].arrival <= time) {

                ready.push(order[next]);

                next++;
            }

            // CPU idle
            if (ready.empty()) {

                int nextArrival =
                    r.processes[order[next]].arrival;

                addSegment(r, -1, time, nextArrival);

                time = nextArrival;

                continue;
            }

            int i = ready.front();

            ready.pop();

            Process &p = r.processes[i];

            // First response time
            if (p.response == -1) {
                p.response = time - p.arrival;
            }

            int start = time;

            int execution = min(quantum, p.remaining);

            time += execution;

            p.remaining -= execution;

            addSegment(r, p.pid, start, time);

            // Add new arrivals during execution
            while (next < n &&
                   r.processes[order[next]].arrival <= time) {

                ready.push(order[next]);

                next++;
            }

            // Reinsert unfinished process
            if (p.remaining > 0) {

                ready.push(i);
            }

            else {

                p.completion = time;

                finished++;
            }
        }

        calculateMetrics(r);

        return r;
    }

    // ================= GANTT CHART =================

    void displayGantt(const Result &r) {

        cout << "\n========== GANTT CHART ==========\n\n";

        for (const auto &s : r.gantt) {

            string name = s.pid == -1
                ? "IDLE"
                : "P" + to_string(s.pid);

            cout << "| " << setw(5) << left
                 << name << " ";
        }

        cout << "|\n";

        if (!r.gantt.empty()) {

            cout << r.gantt.front().start;

            for (const auto &s : r.gantt) {

                cout << setw(8) << s.end;
            }

            cout << "\n";
        }
    }

    // ================= RESULTS =================

    void displayResults(const Result &r) {

        cout << "\n============================================\n";
        cout << "          " << r.algorithm << " RESULTS\n";
        cout << "============================================\n";

        cout << left
             << setw(8) << "PID"
             << setw(12) << "Arrival"
             << setw(10) << "Burst"
             << setw(12) << "Complete"
             << setw(12) << "TAT"
             << setw(12) << "Waiting"
             << setw(12) << "Response"
             << "\n";

        cout << string(78, '-') << "\n";

        for (const auto &p : r.processes) {

            cout << left
                 << setw(8) << ("P" + to_string(p.pid))
                 << setw(12) << p.arrival
                 << setw(10) << p.burst
                 << setw(12) << p.completion
                 << setw(12) << p.turnaround
                 << setw(12) << p.waiting
                 << setw(12) << p.response
                 << "\n";
        }

        cout << fixed << setprecision(2);

        cout << "\nAverage Waiting Time    : "
             << r.avgWaiting;

        cout << "\nAverage Turnaround Time : "
             << r.avgTurnaround;

        cout << "\nAverage Response Time   : "
             << r.avgResponse << "\n";

        displayGantt(r);
    }

    // ================= COMPARISON =================

    void compareAlgorithms(int quantum) {

        vector<Result> results;

        results.push_back(FCFS());

        results.push_back(SJF());

        results.push_back(RoundRobin(quantum));

        results.push_back(PriorityScheduling());

        cout << "\n============================================\n";
        cout << "          ALGORITHM COMPARISON\n";
        cout << "============================================\n";

        cout << left
             << setw(18) << "Algorithm"
             << setw(18) << "Avg Waiting"
             << setw(18) << "Avg TAT"
             << setw(18) << "Avg Response"
             << "\n";

        cout << string(72, '-') << "\n";

        for (const auto &r : results) {

            cout << left
                 << setw(18) << r.algorithm
                 << setw(18) << fixed << setprecision(2)
                 << r.avgWaiting
                 << setw(18) << r.avgTurnaround
                 << setw(18) << r.avgResponse
                 << "\n";
        }

        auto best = min_element(
            results.begin(),
            results.end(),
            [](const Result &a, const Result &b) {
                return a.avgWaiting < b.avgWaiting;
            }
        );

        cout << "\nBest average waiting time: "
             << best->algorithm
             << " (" << best->avgWaiting << ")\n";

        cout << "\nNote: Best here means lowest average waiting time.\n";
    }
};

// ================= MAIN FUNCTION =================

int main() {

    CPUScheduler scheduler;

    int n;

    cout << "\n";
    cout << "============================================\n";
    cout << "       CPU SCHEDULING SIMULATOR\n";
    cout << "============================================\n";

    cout << "\nEnter number of processes: ";

    if (!(cin >> n) || n <= 0 || n > 1000) {
        cout << "Invalid number of processes!\n";
        return 1;
    }

    cout << "\nEnter process details:\n";

    for (int i = 1; i <= n; i++) {

        int arrival, burst, priority;

        cout << "\nProcess P" << i << "\n";

        cout << "Arrival Time: ";

        if (!(cin >> arrival) || arrival < 0) {
            cout << "Invalid arrival time!\n";
            return 1;
        }

        cout << "Burst Time: ";

        if (!(cin >> burst) || burst <= 0) {
            cout << "Invalid burst time!\n";
            return 1;
        }

        cout << "Priority (smaller = higher): ";

        if (!(cin >> priority)) {
            cout << "Invalid priority!\n";
            return 1;
        }

        scheduler.addProcess(
            i, arrival, burst, priority
        );
    }

    int choice;

    do {

        cout << "\n\n";
        cout << "============================================\n";
        cout << "                MAIN MENU\n";
        cout << "============================================\n";

        cout << "1. Display Processes\n";
        cout << "2. FCFS Scheduling\n";
        cout << "3. SJF Scheduling\n";
        cout << "4. Round Robin Scheduling\n";
        cout << "5. Priority Scheduling\n";
        cout << "6. Compare All Algorithms\n";
        cout << "7. Exit\n";

        cout << "\nEnter your choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input!\n";
            break;
        }

        switch (choice) {

            case 1:

                scheduler.displayProcesses();

                break;

            case 2: {

                Result r = scheduler.FCFS();

                scheduler.displayResults(r);

                break;
            }

            case 3: {

                Result r = scheduler.SJF();

                scheduler.displayResults(r);

                break;
            }

            case 4: {

                int quantum;

                cout << "Enter Time Quantum: ";

                if (!(cin >> quantum) || quantum <= 0) {
                    cout << "Invalid time quantum!\n";
                    break;
                }

                Result r = scheduler.RoundRobin(quantum);

                scheduler.displayResults(r);

                break;
            }

            case 5: {

                Result r = scheduler.PriorityScheduling();

                scheduler.displayResults(r);

                break;
            }

            case 6: {

                int quantum;

                cout << "Enter Time Quantum for comparison: ";

                if (!(cin >> quantum) || quantum <= 0) {
                    cout << "Invalid time quantum!\n";
                    break;
                }

                scheduler.compareAlgorithms(quantum);

                break;
            }

            case 7:

                cout << "\nThank you for using CPU Scheduling Simulator!\n";

                break;

            default:

                cout << "\nInvalid choice! Try again.\n";
        }

    } while (choice != 7);

    return 0;
}git 