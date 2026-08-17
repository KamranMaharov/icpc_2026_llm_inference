import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

public class Main {

	enum TaskState {
		Prefill_Pre,
		Prefill_Proc,
		Prefill_Post,
		Decode_Pre,
		Decode_Proc,
		Decode_Post,
	}
	
	
	static class Scanner {
		InputStream in;
		byte[] bb = new byte[200000 * 19];
		int i, n;
		
		Scanner(InputStream in) {
			this.in = in;
		}
		
		byte getc() {
			if (i == n) {
				i = n = 0;
				try {
					n = in.read(bb);
				} catch (IOException e) {
					// pass
				}
			}
			if (i < n && bb[i] < 0) {
				//throw new RuntimeException("no way!!!");
			}
			return i < n ? bb[i++] : 0;
		}
		
		int nextInt() {
			byte c = 0;
			while (c >= 0 && c <= ' ') {
				c = getc();
			}
			
			List<Byte> bytes = new ArrayList<>();
			int res = 0;
			boolean negative = false;
			if ((char)c == '-') {
				bytes.add(c);
				negative = true;
				c = getc();
			}
			
			
			while (c < 0 || c > ' ') {
				bytes.add(c);
				res = res * 10 + (c - '0');
				c = getc();
			}
			
			byte[] primitives = new byte[bytes.size()];
	        for (int i = 0; i < bytes.size(); i++) {
	            // Automatic unboxing from Byte object to primitive byte
	            // Will throw NullPointerException if the list contains a null element
	            primitives[i] = bytes.get(i); 
	        }
			return Integer.parseInt(new String(primitives, StandardCharsets.UTF_8));
			//return negative ? -res : res;
		}
		
		long nextLong() {
			byte c = 0;
	        while (c >= 0 && c <= ' ') {
	            c = getc();
	        }
	        
	        long res = 0;
	        while (c < 0 || c > ' ') {
	            res = res * 10 + (c - '0');
	            c = getc();
	        }
	        return res;
		}
		
		double nextDouble() {
			byte c = 0;
			while (c >= 0 && c <= ' ') {
				c = getc();
			}
			
			if ((char)c == 'E') {
				return -100.0;
			}
			
			List<Byte> bytes = new ArrayList<>();
			StringBuilder sb = new StringBuilder();
			while (c < 0 || c > ' ') {
				bytes.add(c);
				sb.append((char)c);
				c = getc();
			}
			
			byte[] primitives = new byte[bytes.size()];
	        for (int i = 0; i < bytes.size(); i++) {
	            // Automatic unboxing from Byte object to primitive byte
	            // Will throw NullPointerException if the list contains a null element
	            primitives[i] = bytes.get(i); 
	        }
			return Double.parseDouble(new String(primitives, StandardCharsets.UTF_8));
			//return Double.parseDouble(sb.toString());
		}
		
		char[] nextString() {
			byte c = 0;
			while (c >= 0 && c <= ' ') {
				c = getc();
			}
			
			StringBuilder sb = new StringBuilder();
			while (c < 0 || c > ' ') {
				sb.append((char)c);
				c = getc();
			}
			
			return sb.toString().toCharArray();
		}
		
		
		
	}
	
	public static void main(String[] args) throws Exception {
		//BufferedReader in = new BufferedReader(new InputStreamReader(System.in), 200000 * 20);
		Scanner in = new Scanner(System.in);
		BufferedWriter out = new BufferedWriter(new OutputStreamWriter(System.out), 50000000);
		
		
		
		// system parameters
		int K = in.nextInt(); //1<=K<=8
		double S = in.nextDouble(); //1<=S<=10
		double latency_in_ms = in.nextDouble(); // 0.001≤latency_in_ms≤50
		double bandwidth_gbps = in.nextDouble(); // 0.001≤bandwidth_gbps≤100
		int bytes_per_token = in.nextInt(); //1≤bytes_per_token≤pow(10,6)
		int num_layers = in.nextInt(); //1<=num_layers<=64
		
		// scoring parameters
		double SLO1 = in.nextDouble(); //TDR target  0.001≤SLO1≤pow(10,9)
		double SLO2 = in.nextDouble(); //TPOT target 0.001≤SLO2≤pow(10,9)
		double tp_UB = in.nextDouble(); //tp_UB>tp_base
		double tp_base = in.nextDouble(); //0<=tp_base<=pow(10,9)
		double dist_base = in.nextDouble();  //0<=dist_base<=pow(10,9)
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
		boolean finished = true;
		int maxRequestId = -1;
		int[] l_in = new int[2000]; //max 2000 requests
		
		//0<=timestamp<=pow(10,9), in ms, nondecreasing
		while (timestamp >= -0.000001) {
			int eventCount = in.nextInt();
			
			TaskState readyFor = null;
			
			for (int i=0; i<eventCount; i++) {
				char[] eventType = in.nextString();
				if (eventType[0] == 'A') {
					//readyFor = TaskState.Prefill_Pre;
					int requestId = in.nextInt();
					maxRequestId = Math.max(maxRequestId, requestId);
					l_in[requestId] = in.nextInt(); //1<=l_in[i]<=4096
				} else if (eventType[0] == 'T') {
					char[] server = in.nextString();
					char inference_stage = in.nextString()[0];
					char[] step_type = in.nextString();
					
					if (inference_stage == 'P') { //prefill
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
							readyFor = TaskState.Decode_Pre;
						}
					} else { //decode
						if (step_type[2] == 'E') { //PRE
							in.nextInt(); //read constant -1
							int m = in.nextInt();
							for (int rid=0; rid<m; rid++) {
								in.nextInt();//read request id
							}
						} else if (step_type[2] == 'O') { //PROC
							int remote = in.nextInt();
							int m = in.nextInt();
							for (int rid=0; rid<m; rid++) {
								in.nextInt();//read request id
							}
						} else if (step_type[2] == 'S') { //POST
							in.nextInt(); //read constant -1
							int m = in.nextInt();
							for (int rid=0; rid<m; rid++) {
								in.nextInt();//read request id
							}
							readyFor = TaskState.Decode_Pre;
						}
					}
					
					double dur = in.nextDouble();
					
				} else if (eventType[0] == 'X') {
					char direction = in.nextString()[0];
					int remote = in.nextInt();
					long size = in.nextLong();
					char inference_stage = in.nextString()[0];
					int m = in.nextInt();
					for (int rid=0; rid<m; rid++) {
						in.nextInt();//read request id
					}
					
					if (direction == 'U') { //UP
						if (inference_stage == 'P') {
							readyFor = TaskState.Prefill_Proc;
						} if (inference_stage == 'D') {
							readyFor = TaskState.Decode_Proc;
						}
					} else {
						if (inference_stage == 'P') {
							readyFor = TaskState.Prefill_Post;
						} if (inference_stage == 'D') {
							readyFor = TaskState.Decode_Post;
						}
					}
					
				} else if (eventType[0] == 'F') {
					finished = true;
					int rid = in.nextInt();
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
				timestamp = in.nextDouble();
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
			
			timestamp = in.nextDouble(); //printed with 9 decimal places
		}
		
		
		out.close();
	}

}
