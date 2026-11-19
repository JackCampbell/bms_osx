// Decompile client.so functions listed in a file (one hex file-relative address per line, optional
// name after it; the image base Ghidra chose is added) and write their C to an output file.
// Run with analyzeHeadless -process -postScript. Script args: <address list file> <output file>
// client.so is stripped, so the PIC thunks have no names: they are created here and given the
// cspec call fixups (addresses found by the 8b ?? 24 c3 pattern in .text).
// @category bms
import java.io.*;
import java.util.*;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompClient extends GhidraScript {
	static final long[] THUNKS = { 0x239deb, 0x23e1eb, 0x93f40b, 0x93f40f };
	static final String[] THUNK_REGS = { "bx", "cx", "cx", "bx" };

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
		Address base = currentProgram.getImageBase();
		for (int i = 0; i < THUNKS.length; i++) {
			Address a = base.add(THUNKS[i]);
			Function t = getFunctionAt(a);
			if (t == null) {
				t = createFunction(a, "get_pc_thunk_" + THUNK_REGS[i]);
			}
			if (t != null) {
				t.setCallFixup("get_pc_thunk_" + THUNK_REGS[i]);
			}
		}
		DecompInterface di = new DecompInterface();
		DecompileOptions opts = new DecompileOptions();
		di.setOptions(opts);
		di.toggleCCode(true);
		di.toggleSyntaxTree(false);
		di.setSimplificationStyle("decompile");
		di.openProgram(currentProgram);
		try (PrintWriter w = new PrintWriter(new FileWriter(args[1]))) {
			for (String l : lines) {
				String a = l.split("\\s+")[0];
				Address addr = base.add(Long.parseLong(a.replace("0x", ""), 16));
				Function f = getFunctionAt(addr);
				if (f == null) {
					f = createFunction(addr, null);
				}
				if (f == null) {
					w.println("// " + l + ": no function");
					continue;
				}
				DecompileResults res = di.decompileFunction(f, 120, monitor);
				w.println("// ==== " + l);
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
