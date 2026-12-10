// Pre-script: turn off Function ID matching, which gives this game wrong library names.
//@category Setup
import ghidra.app.script.GhidraScript;

public class DisableFunctionID extends GhidraScript {
    @Override
    public void run() throws Exception {
        setAnalysisOption(currentProgram, "Function ID", "false");
        setAnalysisOption(currentProgram, "Library Identification", "false");
        println("Function ID matching turned off");
    }
}
