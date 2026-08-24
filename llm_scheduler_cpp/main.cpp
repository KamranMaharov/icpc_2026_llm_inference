#include <iostream>
#include <deque>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

enum class TaskState {
    Prefill_Pre = 0,
    Prefill_Proc,
    Prefill_Post,
    Decode_Pre,
    Decode_Proc,
    Decode_Post,
    Done,
};

class FastScanner {
private:
    char current_char;
 
    
    char getc() {
        // Safe, non-blocking single character extraction
        if (std::cin.get(current_char)) {
            return current_char;
        }
        return 0; // EOF reached
    }
 
public:
    FastScanner() {
    }
 
    //sometimes we can see -1
    int nextInt() {
        char c = getc();
        
        while (c <= ' ') {
            c = getc();
        }
        int res = 0;
        bool neg = false;
        if (c == '-') {
            neg = true;
            c = getc();
        }
        while (c > ' ') {
            res = res * 10 + (c - '0');
            c = getc();
        }
        return neg ? -res : res;
    }

    //transfer size can be long long
    long long nextLongLong() {
        char c = getc();
        
        while (c <= ' ') {
            c = getc();
        }
        
        long long res = 0;
        while (c > ' ') {
            res = res * 10 + (c - '0');
            c = getc();
        }
        return res;
    }
 
    double nextDouble() {
        char c = getc();
        while (c <= ' ') {
            c = getc();
        }

        if (c == 'E') {//end of stream
            return -100.0;
        }

        std::string sb;
        while (c > ' ') {
            sb.push_back(c);
            c = getc();
        }
        return std::stod(sb);
    }
 
    std::string nextString() {
        char c = getc();
        while (c <= ' ') {
            c = getc();
        }
        std::string sb;
        while (c > ' ') {
            sb.push_back(c);
            c = getc();
        }
        return sb;
    }
 
    
};

int main() {
    // Fast I/O optimization
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    //BufferedReader in = new BufferedReader(new InputStreamReader(System.in), 200000 * 20);
    FastScanner in;
    // BufferedWriter out = new BufferedWriter(new OutputStreamWriter(System.out), 50000000);

    // system parameters
    int K = in.nextInt(); //1<=K<=8
    double S = in.nextDouble(); //1<=S<=10
    double latency_in_ms = in.nextDouble(); // 0.001≤latency_in_ms≤50
    double bandwidth_gbps = in.nextDouble(); // 0.001≤bandwidth_gbps≤100
    int bytes_per_token = in.nextInt(); //1≤bytes_per_token≤pow(10,6)
    int num_layers = in.nextInt(); //1<=num_layers<=64

    // scoring parameters
    //SLO1 and SLO2 units are ms
    double SLO1 = in.nextDouble(); //TDR target 0.001≤SLO1≤pow(10,9)
    double SLO2 = in.nextDouble(); //TPOT target 0.001≤SLO2≤pow(10,9)
    //output rate component: clamp(  sum(lout[i])/total_elapsed_time,   tp_base,   tp_UB    )
    //tp_UB and tp_base units are tokens/ms
    double tp_UB = in.nextDouble(); //tp_UB>tp_base
    double tp_base = in.nextDouble(); //0<=tp_base<=pow(10,9), one-request-at-a-time reference schedule
    //waiting time component: clamp(sqrt(pow(excess_slo1,2) + pow(excess_slo2,2)),   dist_base,   0)
    double dist_base = in.nextDouble(); //0<=dist_base<=pow(10,9)
    double w_tp = in.nextDouble(); //multiply by output rate component
    double w_c = in.nextDouble(); // multiply by waiting time component


    int N = in.nextInt(); //2<=N<=4096
    std::vector<std::pair<int, std::vector<double>>> time_table(N);
    for (int i=0; i<N; i++) {
        int batch_size = in.nextInt(); //1<=batch_size<=4096
        // a missing value is -1
        double prefill_pre = in.nextDouble(); //ms, 0.001<=val<=pow(10,4)
        double prefill_proc = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double prefill_post = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_pre = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_proc = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_post = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        time_table[i] = std::make_pair(batch_size,
                                        std::vector<double>{prefill_pre, prefill_proc, prefill_post,
                                                                decode_pre, decode_proc, decode_post});
    }

    std::sort(time_table.begin(), time_table.end());
    std::vector<std::vector<double> > step_table(4097, std::vector<double>(6, 0.0));

    for (int step_id=0; step_id<6; step_id++) {
        int last_row = -1;
        for (int i=0; i<N; i++) {
            if (i > 0 && time_table[i].first <= time_table[i-1].first) {
                throw std::runtime_error("must be sorted by batch_size already");
            }
            if ((time_table[i].second)[step_id] < -0.00001) {
                continue;
            }
            if (last_row >= 0) {
                int x1 = time_table[last_row].first;
                double y1 = (time_table[last_row].second)[step_id];

                int x2 = time_table[i].first;
                double y2 = (time_table[i].second)[step_id];

                if (x2 <= x1) {
                    throw std::runtime_error("must be sorted by batch_size already");
                }

                for (int x=x1+1; x<x2; x++) { //(x1,x2) open interval
                    double y = (y2-y1) * (x-x1) / (x2-x1) + y1;
                    if (y < 0.0) {
                        //TODO: maybe not exactly true, since double-precision arithmetic can yield
                        //negative but close to zero.
                        throw std::runtime_error("must be sorted by batch_size already");
                    }
                    step_table[x][step_id] = y;
                }
                step_table[x2][step_id] = y2;
            } else {
                int x2 = time_table[i].first;
                double y2 = (time_table[i].second)[step_id];
                for (int x=1; x<x2; x++) {
                    step_table[x][step_id] = y2;
                }
                step_table[x2][step_id] = y2;
            }

            last_row = i;
        }
        if (last_row < 0) {
            throw std::runtime_error("at least one step value must be defined");
        }
        int x1 = time_table[last_row].first;
        double y1 = (time_table[last_row].second)[step_id];
        for (int x=x1+1; x<=4096; x++) {
            step_table[x][step_id] = y1;
        }
    }

    std::vector<std::vector<double> > dp(2001, std::vector<double>(3, 0.0));
    std::vector<std::vector<int> > best_batch(2001, std::vector<int>(3, 0));

    for (int rc=1; rc<=2000; rc++) {
        dp[rc][0] = step_table[rc][(int)TaskState::Decode_Pre];
        best_batch[rc][0] = rc;
        dp[rc][1] = step_table[rc][(int)TaskState::Decode_Proc];
        best_batch[rc][1] = rc;
        dp[rc][2] = step_table[rc][(int)TaskState::Decode_Post];
        best_batch[rc][2] = rc;

        for (int first=rc-1; first>=1; first--) {
            double current_val = step_table[first][(int)TaskState::Decode_Pre] +
                                                dp[rc-first][0];
            if (current_val < dp[rc][0]) {
                dp[rc][0] = current_val;
                best_batch[rc][0] = first;
            }

            current_val = step_table[first][(int)TaskState::Decode_Proc] +
                                                dp[rc-first][1];
            if (current_val < dp[rc][1]) {
                dp[rc][1] = current_val;
                best_batch[rc][1] = first;
            }

            current_val = step_table[first][(int)TaskState::Decode_Post] +
                                                dp[rc-first][2];
            if (current_val < dp[rc][2]) {
                dp[rc][2] = current_val;
                best_batch[rc][2] = first;
            }
        }
    }


/*
    std::vector<int> d_pre_two_batch(2000, 0);

    for (int batch_size=1; batch_size<=2000; batch_size++) {
        double best_time = step_table[batch_size][(int)TaskState::Decode_Pre];
        best_time += latency_in_ms + 8.0 * batch_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //up
        best_time += step_table[batch_size][(int)TaskState::Decode_Proc];
        best_time += latency_in_ms + 8.0 * batch_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //down
        best_time += step_table[batch_size][(int)TaskState::Decode_Post];
        d_pre_two_batch[batch_size] = batch_size;

        for (int first_size = batch_size - 1; first_size >= 1; first_size--) {
            std::vector<double> times(6, 0.0);
            times[0] = 0.0;
            times[1] = times[0] + step_table[first_size][(int)TaskState::Decode_Pre];
            times[2] = times[1] + latency_in_ms + 8.0 * first_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //up
            times[3] = times[2] + step_table[first_size][(int)TaskState::Decode_Proc];
            times[4] = times[3] + latency_in_ms + 8.0 * first_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //down
            times[5] = times[4] + step_table[first_size][(int)TaskState::Decode_Post];

            int second_size = batch_size - first_size;
            times[0] = times[1];
            times[1] = times[0] + step_table[second_size][(int)TaskState::Decode_Pre];
            times[2] = std::max(times[1], times[2]) + latency_in_ms + 8.0 * second_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //up
            times[3] = std::max(times[2], times[3]) + step_table[second_size][(int)TaskState::Decode_Proc];
            times[4] = std::max(times[3], times[4]) + latency_in_ms + 8.0 * second_size * bytes_per_token / (bandwidth_gbps * 1000000.0); //down
            times[5] = std::max(times[4], times[5]) + step_table[second_size][(int)TaskState::Decode_Post];

            if (times[5] < best_time) {
                best_time = times[5];
                d_pre_two_batch[batch_size] = first_size;
                //throw std::runtime_error("oppa!!!");
            }
        }
    }
*/




    if (w_tp > -0.94) {
        //task queue number for edge computer
        const int prefill_pre_queue = 0;
        const int prefill_post_queue = 1;
        const int decode_pre_queue = 2;
        const int decode_post_queue = 3;

        std::vector<std::deque<int> > edge_queues(4);

        //task queue numbers for remote computer
        const int prefill_proc_queue = 0;
        const int decode_proc_queue = 1;
        std::vector<std::vector<std::deque<int> > > remote_queues(K, std::vector<std::deque<int>>(2));

        bool edge_idle = true;
        std::vector<bool> cloud_idle(K, true);
        std::vector<int> remote_requests(K, 0);
        int route_remote = 0;

        std::vector<int> assigned_remote(2000);
        std::vector<bool> is_request_done(2000, false);
        std::vector<int> l_in(2000, 0); //max 2000 requests
        std::vector<double> tdn_time(2000, 0);
        std::vector<double> xdn_time(2000, 0);
        std::vector<long long> bytes_moved(2000, 0);
        double up_queue_busy_till = -5.0;
        double down_queue_busy_till = -5.0;

        double timestamp = in.nextDouble(); //printed with 9 decimal places

        while (timestamp >= -0.00001) {
            int eventCount = in.nextInt();




            for (int event_i=0; event_i<eventCount; event_i++) {
                std::string eventType = in.nextString();
                if (eventType[0] == 'A') {
                    int requestId = in.nextInt();
                    l_in[requestId] = in.nextInt(); //1<=l_in[i]<=4096

                    edge_queues[prefill_pre_queue].push_back(requestId);
                } else if (eventType[0] == 'T') {
                    std::string server = in.nextString();
                    std::string inference_stage = in.nextString();
                    std::string step_type = in.nextString();
                    if (inference_stage[0] == 'P') {
                        //prefill
                        if (step_type[2] == 'E') { //PRE
                            int remote = in.nextInt();
                            int rid = in.nextInt();
                            if (assigned_remote[rid] != remote) {
                                throw std::runtime_error("inconsistency");
                            }
                            if (abs(timestamp - tdn_time[rid]) > 1e-9) {
                                throw std::runtime_error("tdn mismatch");
                            }
                            edge_idle = true;
                        } else if (step_type[2] == 'O') { //PROC
                            int ls = in.nextInt();
                            int le = in.nextInt();
                            //is this remote same as std::string server above
                            int remote = in.nextInt();
                            if ((int)(server[1]-'0') != remote) {
                                throw std::runtime_error("inconsistency");
                            }
                            int rid = in.nextInt();
                            if (abs(timestamp - tdn_time[rid]) > 1e-9) {
                                throw std::runtime_error("tdn mismatch");
                            }
                            xdn_time[rid] = std::max(tdn_time[rid], down_queue_busy_till) + latency_in_ms + 8.0 * l_in[rid] * bytes_per_token / (bandwidth_gbps * 1000000.0);
                            down_queue_busy_till = xdn_time[rid];
                            cloud_idle[remote] = true;
                        } else if (step_type[2] == 'S') { //POST
                            int remote = in.nextInt();
                            int rid = in.nextInt();
                            if (assigned_remote[rid] != remote) {
                                throw std::runtime_error("inconsistency");
                            }
                            edge_idle = true;
                            edge_queues[decode_pre_queue].push_back(rid);
                            if (abs(timestamp - tdn_time[rid]) > 1e-9) {
                                throw std::runtime_error("tdn mismatch");
                            }
                        }
                    } else {
                        //decode
                        if (step_type[2] == 'E') { //PRE
                            int temp = in.nextInt(); //read constant -1
                            int m = in.nextInt();
                            for (int rit=0; rit<m; rit++) {
                                int request_id = in.nextInt();//read request id
                                if (abs(timestamp - tdn_time[request_id]) > 1e-9) {
                                    throw std::runtime_error("tdn mismatch");
                                }
                            }
                            edge_idle = true;
                        } else if (step_type[2] == 'O') { //PROC
                            int remote = in.nextInt();
                            int m = in.nextInt();

                            for (int rit=0; rit<m; rit++) {
                                int request_id = in.nextInt();//read request id
                                if (assigned_remote[request_id] != remote) {
                                    throw std::runtime_error("inconsistency");
                                }
                                if (abs(timestamp - tdn_time[request_id]) > 1e-9) {
                                    throw std::runtime_error("tdn mismatch");
                                }
                                if (rit == 0) {
                                    xdn_time[request_id] = std::max(tdn_time[request_id], down_queue_busy_till) + latency_in_ms + 8.0 * m * bytes_per_token / (bandwidth_gbps * 1000000);
                                    down_queue_busy_till = xdn_time[request_id];
                                } else {
                                    xdn_time[request_id] = down_queue_busy_till;
                                }
                            }
                            cloud_idle[remote] = true;
                        } else if (step_type[2] == 'S') { //POST
                            int temp = in.nextInt(); //read constant -1
                            int m = in.nextInt();
                            for (int rit=0; rit<m; rit++) {
                                int request_id = in.nextInt();//read request id
                                if (!is_request_done[request_id]) {
                                    edge_queues[decode_pre_queue].push_back(request_id);
                                }
                                if (abs(timestamp - tdn_time[request_id]) > 1e-9) {
                                    throw std::runtime_error("tdn mismatch");
                                }
                            }
                            edge_idle = true;
                        }
                    }
                    double dur; dur = in.nextDouble();
                } else if (eventType[0] == 'X') {
                    std::string direction = in.nextString();
                    int remote = in.nextInt();
                    long long size = in.nextLongLong();
                    std::string inference_stage = in.nextString();
                    int m = in.nextInt();
                    for (int rit=0; rit<m; rit++) {
                        int request_id = in.nextInt(); //read request id

                        if (bytes_moved[request_id] != size) {
                            throw std::runtime_error("bytes moved wrong");
                        }

                        if (abs(xdn_time[request_id] - timestamp) > 1e-9) {
                            throw std::runtime_error("xdn mismatch");
                        }

                        if (remote != assigned_remote[request_id]) {
                            throw std::runtime_error("get out!!!");
                        }

                        if (direction[0] == 'U') {
                            //UP
                            if (inference_stage[0] == 'P') {
                                if (m != 1) {
                                    throw std::runtime_error("get out!!!");
                                }
                                remote_queues[remote][prefill_proc_queue].push_back(request_id);
                            }
                            if (inference_stage[0] == 'D') {
                                
                                remote_queues[remote][decode_proc_queue].push_back(request_id);
                            }
                        } else {
                            if (inference_stage[0] == 'P')
                            {
                                if (m != 1) {
                                    throw std::runtime_error("get out!!!");
                                }
                                edge_queues[prefill_post_queue].push_back(request_id);
                            }
                            if (inference_stage[0] == 'D')
                            {
                                
                                edge_queues[decode_post_queue].push_back(request_id);
                            }
                        }

                    }
                    
                } else if (eventType[0] == 'F') {
                    int rid = in.nextInt();
                    is_request_done[rid] = true;
                    if (abs(timestamp - tdn_time[rid]) > 1e-9) {
                        throw std::runtime_error("no way!!!");
                    }
                    auto it = std::find(edge_queues[decode_pre_queue].begin(), edge_queues[decode_pre_queue].end(), rid);
                    if (it != edge_queues[decode_pre_queue].end()) {
                        edge_queues[decode_pre_queue].erase(it);
                    }
                    remote_requests[assigned_remote[rid]]--;
                    if (remote_requests[assigned_remote[rid]] < 0) {
                        throw std::runtime_error("no way!!!");
                    }
                }
            }

            const double factor = 3.0;

            int assignments = 0;
            if (edge_idle) {
                for (int q_id=0; q_id<4; q_id++) {
                    if (q_id <= 1) {
                        if (!edge_queues[q_id].empty()) {
                            assignments++;
                            break;
                        }
                    } else {
                        bool process = false;
                        std::vector<int> current_remote_requests(K, 0);
                        for (int elem_id=0; elem_id < edge_queues[q_id].size(); elem_id++) {
                            int current_active = ++current_remote_requests[assigned_remote[edge_queues[q_id][elem_id]]];
                            if (current_active * factor >= remote_requests[assigned_remote[edge_queues[q_id][elem_id]]]) {
                                process = true;
                            }
                        }
                        if (process) {
                            assignments++;
                            break;
                        }
                    }
                }
            }

            for (int cid=0; cid<K; cid++) {
                if (cloud_idle[cid]) {
                    for (int q_id=0; q_id<2; q_id++) {
                        if (q_id == 0) {
                            if (!remote_queues[cid][q_id].empty()) {
                                assignments++;
                                break;
                            }
                        } else {
                            bool process = false;
                            std::vector<int> current_remote_requests(K, 0);
                            for (int elem_id=0; elem_id < remote_queues[cid][q_id].size(); elem_id++) {
                                int current_active = ++current_remote_requests[assigned_remote[remote_queues[cid][q_id][elem_id]]];
                                if (current_active * factor >= remote_requests[assigned_remote[remote_queues[cid][q_id][elem_id]]]) {
                                    process = true;
                                }
                            }
                            if (process) {
                                assignments++;
                                break;
                            }
                        }
                    }
                }
            }

            if (assignments == 0) {
                std::printf("0\n");
                std::fflush(stdout);
                timestamp = in.nextDouble();
                continue;
            }


            //now time to batch baby!!!
            std::printf("%d\n", assignments);
            if (edge_idle) {

                for (int q_id=0; q_id<4; q_id++) {
                    if (!edge_queues[q_id].empty()) {
                        
                        if (q_id == 0) {
                            int request_id = edge_queues[q_id][0];
                            edge_queues[q_id].pop_front();
                            std::printf("E P PRE %d %d\n", route_remote, request_id);
                            assigned_remote[request_id] = route_remote;
                            remote_requests[route_remote]++;
                            route_remote = (route_remote + 1) % K;
                            tdn_time[request_id] = timestamp + S + step_table[l_in[request_id]][(int)TaskState::Prefill_Pre];
                            //TODO: check the case that up_queue_busy_till can be greater than tdn_time[request_id]
                            xdn_time[request_id] = std::max(tdn_time[request_id], up_queue_busy_till) + latency_in_ms + 8.0 * l_in[request_id] * bytes_per_token / (bandwidth_gbps * 1000000.0);
                            up_queue_busy_till = xdn_time[request_id];
                            bytes_moved[request_id] = ((long long)l_in[request_id]) * bytes_per_token;
                        } else if (q_id == 1) {
                            int request_id = edge_queues[q_id][0];
                            edge_queues[q_id].pop_front();
                            std::printf("E P POST %d %d\n", assigned_remote[request_id], request_id);
                            tdn_time[request_id] = timestamp + S + step_table[l_in[request_id]][(int)TaskState::Prefill_Post];
                        } else if (q_id == 2) { // batch everything

                            std::vector<int> current_remote_requests(K, 0);
                            std::vector<int> chosen_counts(K, 0);
                            for (int elem_id=0; elem_id < edge_queues[q_id].size(); elem_id++) {
                                int current_active = ++current_remote_requests[assigned_remote[edge_queues[q_id][elem_id]]];
                                if (current_active * factor >= remote_requests[assigned_remote[edge_queues[q_id][elem_id]]]) {
                                    if (chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] == 0) {
                                        chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] = 1000000;
                                    }
                                }
                            }

                            std::vector<int> selected;
                            for (int elem_id=0; elem_id < edge_queues[q_id].size(); elem_id++) {
                                if (chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] > 0) {
                                    selected.push_back(edge_queues[q_id][elem_id]);
                                    chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]]--;
                                }
                            }

                            if (selected.empty()) {
                                continue;
                            }


                            // why negative 1 is here
                            int chosen = selected.size();
                            std::printf("E D PRE -1 %d", chosen);
                            std::vector<int> remote_sizes(K, 0);
                            std::vector<double> delivery_time(K, 0);
                            for (int elem_id=0; elem_id<chosen; elem_id++) {
                                int request_id = selected[elem_id];
                                remote_sizes[assigned_remote[request_id]]++;
                                tdn_time[request_id] = timestamp + S + 
                                                            step_table[chosen][(int)TaskState::Decode_Pre];
                                std::printf(" %d", request_id);
                            }

                            double task_done_time = timestamp + S + 
                                                            step_table[chosen][(int)TaskState::Decode_Pre];
                            for (int remote_id=0; remote_id<K; remote_id++) {
                                if (remote_sizes[remote_id] == 0) {
                                    continue;
                                }
                                delivery_time[remote_id] = std::max(task_done_time, up_queue_busy_till) +
                                                            latency_in_ms + 8.0 * remote_sizes[remote_id] * bytes_per_token / (bandwidth_gbps * 1000000.0);
                                up_queue_busy_till = delivery_time[remote_id];
                            }

                            for (int elem_id=0; elem_id<chosen; elem_id++) {
                                int request_id = selected[elem_id];
                                
                                xdn_time[request_id] = delivery_time[assigned_remote[request_id]];
                                bytes_moved[request_id] = ((long long)remote_sizes[assigned_remote[request_id]]) * bytes_per_token;
                            }

                            std::printf("\n");
                            std::deque<int> new_edge_queue;
                            int selected_id = 0;
                            for (int elem_id=0; elem_id<edge_queues[q_id].size(); elem_id++) {
                                if (selected_id < selected.size() && edge_queues[q_id][elem_id] == selected[selected_id]) {
                                    selected_id++;
                                    continue;
                                }
                                new_edge_queue.push_back(edge_queues[q_id][elem_id]);
                            }
                            edge_queues[q_id] = new_edge_queue;
                        } else if (q_id == 3) {

                            std::vector<int> current_remote_requests(K, 0);
                            std::vector<int> chosen_counts(K, 0);
                            for (int elem_id=0; elem_id < edge_queues[q_id].size(); elem_id++) {
                                int current_active = ++current_remote_requests[assigned_remote[edge_queues[q_id][elem_id]]];
                                if (current_active * factor >= remote_requests[assigned_remote[edge_queues[q_id][elem_id]]]) {
                                    if (chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] == 0) {
                                        chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] = 1000000;
                                    }
                                }
                            }

                            std::vector<int> selected;
                            for (int elem_id=0; elem_id < edge_queues[q_id].size(); elem_id++) {
                                if (chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]] > 0) {
                                    selected.push_back(edge_queues[q_id][elem_id]);
                                    chosen_counts[assigned_remote[edge_queues[q_id][elem_id]]]--;
                                }
                            }

                            if (selected.empty()) {
                                continue;
                            }





                            int chosen = selected.size();
                            std::printf("E D POST -1 %d", chosen);
                            for (int elem_id=0; elem_id<chosen; elem_id++) {
                                int request_id = selected[elem_id];
                                tdn_time[request_id] = timestamp + S + 
                                                            step_table[chosen][(int)TaskState::Decode_Post];
                                std::printf(" %d", selected[elem_id]);
                            }
                            std::printf("\n");
                            std::deque<int> new_edge_queue;
                            int selected_id = 0;
                            for (int elem_id=0; elem_id<edge_queues[q_id].size(); elem_id++) {
                                if (selected_id < selected.size() && edge_queues[q_id][elem_id] == selected[selected_id]) {
                                    selected_id++;
                                    continue;
                                }
                                new_edge_queue.push_back(edge_queues[q_id][elem_id]);
                            }
                            edge_queues[q_id] = new_edge_queue;
                        }

                        edge_idle = false;
                        break;
                    }
                }
            }




            for (int cid=0; cid<K; cid++) {
                if (!cloud_idle[cid]) {
                    continue;
                }

                for (int q_id=0; q_id<2; q_id++) {
                    if (!remote_queues[cid][q_id].empty()) {

                        if (q_id == 0) {
                            int request_id = remote_queues[cid][q_id][0];
                            remote_queues[cid][q_id].pop_front();
                            std::printf("C%d P PROC 0 %d %d %d\n", assigned_remote[request_id], num_layers,                        assigned_remote[request_id], request_id);
                            tdn_time[request_id] = timestamp + S + step_table[l_in[request_id]][(int)TaskState::Prefill_Proc];
                            bytes_moved[request_id] = ((long long)l_in[request_id] ) * bytes_per_token;
                        } else {
                            if (remote_queues[cid][q_id].size() * factor < remote_requests[cid]) {
                                continue;
                            }
                            int chosen = 0;
                            while (chosen * factor < remote_requests[cid]) {
                                chosen++;
                            }
                            chosen = remote_queues[cid][q_id].size();
                            std::printf("C%d D PROC %d %d", cid, cid, chosen);

                            for (int elem_id=0; elem_id<chosen; elem_id++) {
                                int request_id = remote_queues[cid][q_id][elem_id];
                                tdn_time[request_id] = timestamp + S + 
                                                            step_table[chosen][(int)TaskState::Decode_Proc];
                                bytes_moved[request_id] = ((long long)chosen) * bytes_per_token;
                                if (assigned_remote[request_id] != cid) {
                                    throw std::runtime_error("inconsistency");
                                }
                                std::printf(" %d", request_id);
                            }
                            std::printf("\n");
                            while (chosen > 0) {
                                remote_queues[cid][q_id].pop_front();
                                chosen--;
                            }
                        }


                        cloud_idle[cid] = false;
                        break;
                    }
                }

            }


            std::fflush(stdout);
            timestamp = in.nextDouble(); // printed with 9 decimal places
        }


        return 0;
    }




    std::vector<std::deque<int>> cloud(K);
    std::vector<bool> cloud_idle(K, true);

    std::deque<int> edge;
    bool edge_idle = true;

    double timestamp = in.nextDouble(); //printed with 9 decimal places

    int route_remote = 0;
    std::vector<TaskState> request_state(2000);
    std::vector<int> assigned_remote(2000);
    std::vector<int> l_in(2000, 0); //max 2000 requests

    //0<=timestamp<=pow(10,9), in ms, nondecreasing
    while (timestamp >= -0.00001) {
        int eventCount = in.nextInt();

        for (int event_i=0; event_i<eventCount; event_i++) {
            std::string eventType = in.nextString();
            if (eventType[0] == 'A') {
                int requestId = in.nextInt();
                edge.push_back(requestId);
                l_in[requestId] = in.nextInt(); //1<=l_in[i]<=4096
                request_state[requestId] = TaskState::Prefill_Pre;
            } else if (eventType[0] == 'T') {
                std::string server = in.nextString();
                std::string inference_stage = in.nextString();
                std::string step_type = in.nextString();
                if (inference_stage[0] == 'P') {
                    //prefill
                    if (step_type[2] == 'E') { //PRE
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                        edge_idle = true;
                    } else if (step_type[2] == 'O') { //PROC
                        int ls = in.nextInt();
                        int le = in.nextInt();
                        //is this remote same as std::string server above
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                        cloud_idle[remote] = true;
                    } else if (step_type[2] == 'S') { //POST
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                        edge_idle = true;
                        edge.push_back(rid);
                        request_state[rid] = TaskState::Decode_Pre;
                    }
                } else {
                    //decode
                    if (step_type[2] == 'E') { //PRE
                        int temp = in.nextInt(); //read constant -1
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            temp = in.nextInt();//read request id
                        }
                        edge_idle = true;
                    } else if (step_type[2] == 'O') { //PROC
                        int remote = in.nextInt();
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            int temp = in.nextInt();//read request id
                        }
                        cloud_idle[remote] = true;
                    } else if (step_type[2] == 'S') { //POST
                        int temp = in.nextInt(); //read constant -1
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            int request_id = in.nextInt();//read request id
                            if (request_state[request_id] != TaskState::Done) {
                                edge.push_back(request_id);
                                request_state[request_id] = TaskState::Decode_Pre;
                            }
                        }
                        edge_idle = true;
                    }
                }
                double dur; dur = in.nextDouble();
            } else if (eventType[0] == 'X') {
                std::string direction = in.nextString();
                int remote = in.nextInt();
                long long size = in.nextLongLong();
                std::string inference_stage = in.nextString();
                int m = in.nextInt();
                for (int rid=0; rid<m; rid++) {
                    int request_id = in.nextInt(); //read request id

                    if (remote != assigned_remote[request_id]) {
                        throw std::runtime_error("get out!!!");
                    }


                    if (direction[0] == 'U') {
                        //UP
                        if (inference_stage[0] == 'P') {
                            if (m != 1) {
                                throw std::runtime_error("get out!!!");
                            }
                            request_state[request_id] = TaskState::Prefill_Proc;
                            cloud[remote].push_back(request_id);
                        }
                        if (inference_stage[0] == 'D') {
                            if (m != 1) {
                                throw std::runtime_error("get out!!!");
                            }
                            request_state[request_id] = TaskState::Decode_Proc;
                            cloud[remote].push_back(request_id);
                        }
                    } else {
                        if (inference_stage[0] == 'P')
                        {
                            if (m != 1) {
                                throw std::runtime_error("get out!!!");
                            }
                            request_state[request_id] = TaskState::Prefill_Post;
                            edge.push_back(request_id);
                        }
                        if (inference_stage[0] == 'D')
                        {
                            if (m != 1) {
                                throw std::runtime_error("get out!!!");
                            }
                            request_state[request_id] = TaskState::Decode_Post;
                            edge.push_back(request_id);
                        }
                    }

                }
                
            } else if (eventType[0] == 'F') {
                int rid = in.nextInt();
                request_state[rid] = TaskState::Done;
            }
        }

        int assignments = 0;
        if (edge_idle) {
            while ((!edge.empty()) && request_state[edge[0]] == TaskState::Done) {
                edge.pop_front();
            }
            if (!edge.empty()) {
                assignments++;
            }
        }
        for (int cid=0; cid<K; cid++) {
            if (cloud_idle[cid] && (!cloud[cid].empty())) {
                assignments++;
            }
        }

        if (assignments == 0) {
            std::printf("0\n");
            std::fflush(stdout);
            timestamp = in.nextDouble();
            continue;
        }



        std::printf("%d\n", assignments);
        if (edge_idle && (!edge.empty())) {
            int request_id = edge[0];
            edge.pop_front();

            if (request_state[request_id] == TaskState::Prefill_Proc || request_state[request_id] == TaskState::Decode_Proc) {
                throw std::runtime_error("no way!!!");
            }

            if (request_state[request_id] == TaskState::Prefill_Pre) {
                std::printf("E P PRE %d %d\n", route_remote, request_id);
                assigned_remote[request_id] = route_remote;
                route_remote = (route_remote + 1) % K;
            } else if (request_state[request_id] == TaskState::Prefill_Post) {
                std::printf("E P POST %d %d\n", assigned_remote[request_id], request_id);
            } else if (request_state[request_id] == TaskState::Decode_Pre) {
                // why negative 1 is here
                std::printf("E D PRE -1 1 %d\n", request_id);
            } else if (request_state[request_id] == TaskState::Decode_Post) {
                std::printf("E D POST -1 1 %d\n", request_id);
            }

            
            edge_idle = false;
        }


        for (int cid=0; cid<K; cid++) {
            if (cloud_idle[cid] && (!cloud[cid].empty())) {
                int request_id = cloud[cid][0];
                cloud[cid].pop_front();

                if (request_state[request_id] != TaskState::Prefill_Proc && request_state[request_id] != TaskState::Decode_Proc) {
                    throw std::runtime_error("no way!!!");
                }

                if (request_state[request_id] == TaskState::Prefill_Proc) {
                    std::printf("C%d P PROC 0 %d %d %d\n", assigned_remote[request_id], num_layers, assigned_remote[request_id], request_id);
                } else if (request_state[request_id] == TaskState::Decode_Proc) {
                    std::printf("C%d D PROC %d 1 %d\n", assigned_remote[request_id], assigned_remote[request_id], request_id);
                }


                cloud_idle[cid] = false;
            }
        }


        std::fflush(stdout);
        timestamp = in.nextDouble(); // printed with 9 decimal places
    }
    return 0;
}