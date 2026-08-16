import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;

public class Main {

	enum TaskState {
		Prefill_Pre,
		Prefill_Proc,
		Prefill_Post,
		Decode_Pre,
		Decode_Proc,
		Decode_Post,
	}
	
	public static void main(String[] args) throws Exception {
		BufferedReader in = new BufferedReader(new InputStreamReader(System.in), 200000 * 20);
		BufferedWriter out = new BufferedWriter(new OutputStreamWriter(System.out), 50000000);
		
		
		
		String[] line = in.readLine().split(" ");
		// system parameters
		int K = Integer.parseInt(line[0]); //1<=K<=8
		double S = Double.parseDouble(line[1]); //1<=S<=10
		double latency_in_ms = Double.parseDouble(line[2]); // 0.001≤latency_in_ms≤50
		double bandwidth_gbps = Double.parseDouble(line[3]); // 0.001≤bandwidth_gbps≤100
		int bytes_per_token = Integer.parseInt(line[4]); //1≤bytes_per_token≤pow(10,6)
		int num_layers = Integer.parseInt(line[5]); //1<=num_layers<=64
		
		line = in.readLine().split(" ");
		// scoring parameters
		double SLO1 = Double.parseDouble(line[0]); //TDR target  0.001≤SLO1≤pow(10,9)
		double SLO2 = Double.parseDouble(line[1]); //TPOT target 0.001≤SLO2≤pow(10,9)
		double tp_UB = Double.parseDouble(line[2]); //tp_UB>tp_base
		double tp_base = Double.parseDouble(line[3]); //0<=tp_base<=pow(10,9)
		double dist_base = Double.parseDouble(line[4]);  //0<=dist_base<=pow(10,9)
		double w_tp = Double.parseDouble(line[5]);
		double w_c = Double.parseDouble(line[6]);
		
		int N = Integer.parseInt(in.readLine()); //2<=N<=4096
		
		for (int i=0; i<N; i++) {
			line = in.readLine().split(" ");
			
			int batch_size = Integer.parseInt(line[0]); //1<=batch_size<=4096
			// a missing value is -1
			double prefill_pre = Double.parseDouble(line[1]); //ms, 0.001<=val<=pow(10,4)
			double prefill_proc = Double.parseDouble(line[2]); //ms 0.001<=val<=pow(10,4)
			double prefill_post = Double.parseDouble(line[3]); //ms 0.001<=val<=pow(10,4)
			double decode_pre = Double.parseDouble(line[4]); //ms 0.001<=val<=pow(10,4)
			double decode_proc = Double.parseDouble(line[5]); //ms 0.001<=val<=pow(10,4)
			double decode_post = Double.parseDouble(line[6]); //ms 0.001<=val<=pow(10,4)
		}
		
		String timestamp = in.readLine(); //printed with 9 decimal places
		int activeRequest = -1;
		boolean finished = true;
		int maxRequestId = -1;
		int[] l_in = new int[2000]; //max 2000 requests
		
		//0<=timestamp<=pow(10,9), in ms, nondecreasing
		while (!timestamp.equals("END")) {
			Integer eventCount = Integer.parseInt(in.readLine());
			
			TaskState readyFor = null;
			
			for (int i=0; i<eventCount; i++) {
				line = in.readLine().split(" ");
				if (line[0].equals("ARR")) {
					//readyFor = TaskState.Prefill_Pre;
					int requestId = Integer.parseInt(line[1]);
					maxRequestId = Math.max(maxRequestId, requestId);
					l_in[requestId] = Integer.parseInt(line[2]); //1<=l_in[i]<=4096
				} else if (line[0].equals("TDN")) {
					if (line[2].equals("P") && line[3].equals("POST")) {
						readyFor = TaskState.Decode_Pre;
					} else if (line[2].equals("D") && line[3].equals("POST")) {
						readyFor = TaskState.Decode_Pre;
					}
				} else if (line[0].equals("XDN")) {
					if (line[1].equals("UP") && line[4].equals("PRE")) {
						readyFor = TaskState.Prefill_Proc;
					} else if (line[1].equals("DOWN") && line[4].equals("PRE")) {
						readyFor = TaskState.Prefill_Post;
					} else if (line[1].equals("UP") && line[4].equals("DEC")) {
						readyFor = TaskState.Decode_Proc;
					} else if (line[1].equals("DOWN") && line[4].equals("DEC")) {
						readyFor = TaskState.Decode_Post;
					}
				} else if (line[0].equals("FIN")) {
					finished = true;
				}
			}
			
			if (finished) {
				readyFor = null;
				if (maxRequestId > activeRequest) {
					activeRequest++;
					finished = false;
					readyFor = TaskState.Prefill_Pre;
				}
			}
			
			if (readyFor == null) {
				out.write("0\n");
				out.flush();
				timestamp = in.readLine();
				continue;
			}
			
			out.write("1\n");
			if (readyFor.equals(TaskState.Prefill_Pre)) {
				//TODO: use string interpolation to speedup
				out.write("E P PRE 0 " + activeRequest + "\n");
			} else if (readyFor.equals(TaskState.Prefill_Proc)) {
				out.write("C0 P PROC 0 " + num_layers + " 0 " + activeRequest + "\n");
			} else if (readyFor.equals(TaskState.Prefill_Post)) {
				out.write("E P POST 0 " + activeRequest + "\n");
			} else if (readyFor.equals(TaskState.Decode_Pre)) {
				//why negative 1 is here
				out.write("E D PRE -1 1 " + activeRequest + "\n");
			} else if (readyFor.equals(TaskState.Decode_Proc)) {
				out.write("C0 D PROC 0 1 " + activeRequest + "\n");
			} else if (readyFor.equals(TaskState.Decode_Post)) {
				//why negative 1 is here
				out.write("E D POST -1 1 " + activeRequest + "\n");
			}
			out.flush();
			
			timestamp = in.readLine(); //printed with 9 decimal places
		}
		
		in.close();
		out.close();
	}

}
