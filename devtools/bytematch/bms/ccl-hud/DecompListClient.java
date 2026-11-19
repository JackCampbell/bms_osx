// Client variant of cb-npc1/ghidra/DecompList.java. Decompile functions listed in a file (one hex file-relative address per line, optional name after it;
// the image base Ghidra chose is added)
// and write their C to an output file. Run with analyzeHeadless -process -postScript.
// Script args: <address list file> <output file>
// @category bms
import java.io.*;
import java.util.*;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompListClient extends GhidraScript {
	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		List<String> lines = new ArrayList<>();
		try (BufferedReader r = new BufferedReader(new FileReader(args[0]))) {
			String l;
			while ((l = r.readLine()) != null) {
				l = l.trim();
				if (!l.isEmpty()) {
					lines.add(l);
				}
			}
		}
		DecompInterface di = new DecompInterface();
		DecompileOptions opts = new DecompileOptions();
		di.setOptions(opts);
		di.toggleCCode(true);
		di.toggleSyntaxTree(false);
		di.setSimplificationStyle("decompile");
		// Ghidra names the PIC thunks __x86_get_pc_thunk_bx etc., so the cspec's call fixups
		// (keyed on __x86.get_pc_thunk.bx) don't apply; attach them by hand.
		// client.so is stripped: create the PIC thunks found by call count (tools: decomp.sh).
		long[][] thunks = { {0x239deb, 'b'}, {0x23e1eb, 'c'}, {0x93f40f, 'b'}, {0x93f40b, 'c'} };
		for (long[] th : thunks) {
			Address ta = currentProgram.getImageBase().add(th[0]);
			Function tf = getFunctionAt(ta);
			if (tf == null) {
				tf = createFunction(ta, null);
			}
			if (tf != null) {
				tf.setName("__x86_get_pc_thunk_" + (th[1] == 'b' ? "bx" : "cx"), ghidra.program.model.symbol.SourceType.USER_DEFINED);
			}
		}
		for (Function t : currentProgram.getFunctionManager().getFunctions(true)) {
			String n = t.getName();
			if (n.contains("get_pc_thunk")) {
				String reg = n.substring(n.lastIndexOf('_') + 1);
				t.setCallFixup("get_pc_thunk_" + reg);
			}
		}
		di.openProgram(currentProgram);
		try (PrintWriter w = new PrintWriter(new FileWriter(args[1]))) {
			for (String l : lines) {
				String a = l.split("\\s+")[0];
				Address addr = currentProgram.getImageBase().add(Long.parseLong(a.replace("0x", ""), 16));
				Function f = getFunctionAt(addr);
				if (f == null) {
					f = createFunction(addr, null);
				}
				if (f == null) {
					w.println("// " + l + ": no function");
					continue;
				}
				DecompileResults res = di.decompileFunction(f, 120, monitor);
				w.println("// ==== " + a + " " + f.getName(true));
				if (res.decompileCompleted()) {
					w.println(res.getDecompiledFunction().getC());
				}
				else {
					w.println("// decompile failed: " + res.getErrorMessage());
				}
				w.flush();
			}
		}
		di.dispose();
	}
}
