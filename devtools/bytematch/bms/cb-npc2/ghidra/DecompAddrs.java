// Decompile functions at the given addresses and write C to a file.
// usage (headless postScript): DecompAddrs.java <addrs-file> <out-file>
//   addrs-file: one "0xADDR NAME" per line (name is only echoed).
//@category BMS

import java.io.*;
import java.util.*;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompAddrs extends GhidraScript {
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
				Address a = toAddr(Long.decode(parts[0]));
				Function f = getFunctionAt(a);
				if (f == null) {
					disassemble(a);
					f = createFunction(a, null);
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
