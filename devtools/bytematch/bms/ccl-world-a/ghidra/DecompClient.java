// Decompile functions at the given addresses and write C to a file.
// usage (headless postScript): DecompClient.java <addrs-file> <out-file>
//   addrs-file: one "0xADDR NAME" per line (name is only echoed).
//@category BMS

import java.io.*;
import java.util.*;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompClient extends GhidraScript {
	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		List<String> lines = new ArrayList<>();
		try (BufferedReader r = new BufferedReader(new FileReader(args[0]))) {
			String l;
			while ((l = r.readLine()) != null) {
				if (!l.isBlank()) lines.add(l.trim());
			}
		}
		// without auto-analysis the PIC thunks have no call fixups; set them so %ebx/%ecx become GOT constants
		// client.so is stripped: the thunk addresses come from a byte scan (lane report)
		long[] thunkAddrs = {0x239debL, 0x23e1ebL, 0x93f40fL, 0x93f40bL};
		String[] thunkRegs = {"bx", "cx", "bx", "cx"};
		for (int i = 0; i < thunkAddrs.length; i++) {
			Address ta = currentProgram.getImageBase().add(thunkAddrs[i]);
			disassemble(ta);
			Function tf = getFunctionAt(ta);
			if (tf == null) tf = createFunction(ta, null);
			if (tf != null) tf.setCallFixup("get_pc_thunk_" + thunkRegs[i]);
		}
		DecompInterface ifc = new DecompInterface();
		DecompileOptions opts = new DecompileOptions();
		ifc.setOptions(opts);
		ifc.toggleCCode(true);
		ifc.toggleSyntaxTree(false);
		ifc.setSimplificationStyle("decompile");
		ifc.openProgram(currentProgram);
		try (PrintWriter out = new PrintWriter(new FileWriter(args[1]))) {
			for (String l : lines) {
				String[] parts = l.split("\\s+", 2);
				// manifest addresses are ELF virtual addresses; Ghidra loads the .so at its image base
				Address a = currentProgram.getImageBase().add(Long.decode(parts[0]));
				disassemble(a);
				Function f = getFunctionAt(a);
				if (f == null) {
					f = createFunction(a, null);
				} else {
					ghidra.app.cmd.function.CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
				}
				out.println("// ==== " + l);
				if (f == null) {
					out.println("// (no function)");
					continue;
				}
				DecompileResults res = ifc.decompileFunction(f, 120, monitor);
				if (res != null && res.decompileCompleted()) {
					out.println(res.getDecompiledFunction().getC());
				} else {
					out.println("// decompile failed: " + (res == null ? "null" : res.getErrorMessage()));
				}
			}
		}
		ifc.dispose();
	}
}
