import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;

public class Main {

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
			double prefill_pre = Double.parseDouble(line[1]); //ms
			double prefill_proc = Double.parseDouble(line[2]); //ms
			double prefill_post = Double.parseDouble(line[3]); //ms
			double decode_pre = Double.parseDouble(line[4]); //ms
			double decode_proc = Double.parseDouble(line[5]); //ms
			double decode_post = Double.parseDouble(line[6]); //ms
		}
		
		
		
		in.close();
		out.close();
	}

}
