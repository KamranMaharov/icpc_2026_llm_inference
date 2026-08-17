#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

enum class TaskState {
    Prefill_Pre,
    Prefill_Proc,
    Prefill_Post,
    Decode_Pre,
    Decode_Proc,
    Decode_Post,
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
    double SLO1 = in.nextDouble(); //TDR target 0.001≤SLO1≤pow(10,9)
    double SLO2 = in.nextDouble(); //TPOT target 0.001≤SLO2≤pow(10,9)
    double tp_UB = in.nextDouble(); //tp_UB>tp_base
    double tp_base = in.nextDouble(); //0<=tp_base<=pow(10,9)
    double dist_base = in.nextDouble(); //0<=dist_base<=pow(10,9)
    double w_tp = in.nextDouble();
    double w_c = in.nextDouble();

    int N = in.nextInt(); //2<=N<=4096
    for (int i=0; i<N; i++) {
        int batch_size = in.nextInt(); //1<=batch_size<=4096
        // a missing value is -1
        double prefill_pre = in.nextDouble(); //ms, 0.001<=val<=pow(10,4)
        double prefill_proc = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double prefill_post = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_pre = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_proc = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
        double decode_post = in.nextDouble(); //ms 0.001<=val<=pow(10,4)
    }

    double timestamp = in.nextDouble(); //printed with 9 decimal places
    int activeRequest = -1;
    bool finished = true;
    int maxRequestId = -1;
    std::vector<int> l_in(2000, 0); //max 2000 requests

    //0<=timestamp<=pow(10,9), in ms, nondecreasing
    while (timestamp >= -0.00001) {
        int eventCount = in.nextInt();
        bool hasReadyFor = false;
        TaskState readyFor;

        for (int i=0; i<eventCount; i++) {
            std::string eventType = in.nextString();
            if (eventType[0] == 'A') {
                //readyFor = TaskState.Prefill_Pre;
                int requestId = in.nextInt();
                maxRequestId = std::max(maxRequestId, requestId);
                l_in[requestId] = in.nextInt(); //1<=l_in[i]<=4096
            } else if (eventType[0] == 'T') {
                std::string server = in.nextString();
                std::string inference_stage = in.nextString();
                std::string step_type = in.nextString();
                if (inference_stage[0] == 'P') {
                    //prefill
                    if (step_type[2] == 'E') { //PRE
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                    } else if (step_type[2] == 'O') { //PROC
                        int ls = in.nextInt();
                        int le = in.nextInt();
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                    } else if (step_type[2] == 'S') { //POST
                        int remote = in.nextInt();
                        int rid = in.nextInt();
                        readyFor = TaskState::Decode_Pre;
                        hasReadyFor = true;
                    }
                } else {
                    //decode
                    if (step_type[2] == 'E') { //PRE
                        int temp = in.nextInt(); //read constant -1
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            temp = in.nextInt();//read request id
                        }
                    } else if (step_type[2] == 'O') { //PROC
                        int remote = in.nextInt();
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            int temp = in.nextInt();//read request id
                        }
                    } else if (step_type[2] == 'S') { //POST
                        int temp = in.nextInt(); //read constant -1
                        int m = in.nextInt();
                        for (int rid=0; rid<m; rid++) {
                            temp = in.nextInt();//read request id
                        }
                        readyFor = TaskState::Decode_Pre;
                        hasReadyFor = true;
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
                    int temp = in.nextInt(); //read request id
                }
                if (direction[0] == 'U') {
                    //UP
                    if (inference_stage[0] == 'P') {
                        readyFor = TaskState::Prefill_Proc;
                        hasReadyFor = true;
                    }
                    if (inference_stage[0] == 'D') {
                        readyFor = TaskState::Decode_Proc;
                        hasReadyFor = true;
                    }
                } else {
                    if (inference_stage[0] == 'P')
                    {
                        readyFor = TaskState::Prefill_Post;
                        hasReadyFor = true;
                    }
                    if (inference_stage[0] == 'D')
                    {
                        readyFor = TaskState::Decode_Post;
                        hasReadyFor = true;
                    }
                }
            }
            else if (eventType[0] == 'F')
            {
                finished = true;
                int rid = in.nextInt();
            }
        }
        if (finished)
        {
            hasReadyFor = false;
            if (maxRequestId > activeRequest)
            {
                activeRequest++;
                finished = false;
                readyFor = TaskState::Prefill_Pre;
                hasReadyFor = true;
            }
        }
        if (!hasReadyFor)
        {
            std::printf("0\n");
            std::fflush(stdout);
            timestamp = in.nextDouble();
            continue;
        }
        std::printf("1\n");
        if (readyFor == TaskState::Prefill_Pre)
        { // TODO: use string interpolation to speedup
            std::printf("E P PRE 0 %d\n", activeRequest);
        }
        else if (readyFor == TaskState::Prefill_Proc)
        {
            std::printf("C0 P PROC 0 %d 0 %d\n", num_layers, activeRequest);
        }
        else if (readyFor == TaskState::Prefill_Post)
        {
            std::printf("E P POST 0 %d\n", activeRequest);
        }
        else if (readyFor == TaskState::Decode_Pre)
        { // why negative 1 is here
            std::printf("E D PRE -1 1 %d\n", activeRequest);
        }
        else if (readyFor == TaskState::Decode_Proc)
        {
            std::printf("C0 D PROC 0 1 %d\n", activeRequest);
        }
        else if (readyFor == TaskState::Decode_Post)
        { // why negative 1 is here
            std::printf("E D POST -1 1 %d\n", activeRequest);
        }
        std::fflush(stdout);
        timestamp = in.nextDouble(); // printed with 9 decimal places
    }
    return 0;
}