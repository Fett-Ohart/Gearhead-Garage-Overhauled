// Exports every decompiled function, with its address, to one C file plus an index.
//@category Export
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;

public class ExportDecompiled extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File outDir = new File(args.length > 0 ? args[0] : System.getProperty("user.home") + "/ghidra-export");
        outDir.mkdirs();
        DecompInterface ifc = new DecompInterface();
        ifc.setOptions(new DecompileOptions());
        ifc.toggleCCode(true);
        ifc.toggleSyntaxTree(false);
        ifc.setSimplificationStyle("decompile");
        if (!ifc.openProgram(currentProgram)) {
            printerr("Decompiler could not open the program: " + ifc.getLastMessage());
            return;
        }
        FunctionManager fm = currentProgram.getFunctionManager();
        int total = fm.getFunctionCount(), done = 0, failed = 0;
        try (PrintWriter c = new PrintWriter(new OutputStreamWriter(new FileOutputStream(new File(outDir, "ghg_decompiled.c")), "UTF-8"));
             PrintWriter idx = new PrintWriter(new OutputStreamWriter(new FileOutputStream(new File(outDir, "ghg_functions.tsv")), "UTF-8"))) {
            idx.println("address\tname\tsize_bytes\tthunk\tsignature");
            c.println("// Decompiled by Ghidra from " + currentProgram.getName());
            FunctionIterator it = fm.getFunctions(true);
            while (it.hasNext() && !monitor.isCancelled()) {
                Function f = it.next();
                String sig = f.getPrototypeString(false, true).replace('\t', ' ');
                idx.println(f.getEntryPoint() + "\t" + f.getName(true) + "\t" + f.getBody().getNumAddresses() + "\t" + f.isThunk() + "\t" + sig);
                c.println();
                c.println("// ==== " + f.getName(true) + " @ " + f.getEntryPoint() + " ====");
                DecompileResults r = ifc.decompileFunction(f, 120, monitor);
                if (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null) {
                    c.println(r.getDecompiledFunction().getC());
                } else {
                    failed++;
                    c.println("// DECOMPILE FAILED: " + (r == null ? "no result" : r.getErrorMessage()));
                }
                done++;
                if (done % 200 == 0) println("Decompiled " + done + " / " + total);
            }
        } finally {
            ifc.dispose();
        }
        println("Done: " + done + " functions, " + failed + " failed. Output in " + outDir);
    }
}
