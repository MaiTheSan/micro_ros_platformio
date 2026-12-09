"""PlatformIO target to check the flashed application over its debug probe."""
import subprocess
from pathlib import Path

Import("env")


def check_board(source, target, env):
    elf = Path(env.subst("$BUILD_DIR/${PROGNAME}.elf")).resolve()
    nm = env.WhereIs("arm-none-eabi-nm")
    listing = subprocess.check_output([nm, str(elf)], text=True)
    symbols = {}
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) == 3:
            symbols[fields[2]] = "0x" + fields[0]

    if "idle_timeouts" in symbols:
        counter, window = "idle_timeouts", 250
        checks = [
            f"if {{[mrw {symbols['tx_complete']}] != 1}} {{error {{TX incomplete}}}}",
            f"if {{[mrw {symbols['uart_errors']}] != 0}} {{error {{UART error}}}}",
        ]
    elif "test_messages" in symbols:
        counter, window = "test_messages", 5000
        checks = []
    else:
        counter, window = "agent_replies", 3000
        checks = []

    address = symbols[counter]
    checks += [
        f"set first [mrw {address}]",
        f"sleep {window}",
        f"set last [mrw {address}]",
        f"echo [format {{{counter} %d -> %d}} $first $last]",
        "if {$first == $last} {error {Counter did not advance}}",
    ]
    # Always resume the firmware after checking that its symbols match flash.
    verify = f"set bad [catch {{verify_image {{{elf.as_posix()}}}}} reason]"
    commands = ["gdb_port disabled", "telnet_port disabled", "tcl_port disabled",
                "init", "halt", verify, "resume", "if {$bad} {shutdown error}"]
    commands += ["if {[catch {" + "\n".join(checks)
                 + "} reason]} {echo $reason; shutdown error}", "shutdown"]
    package = Path(env.PioPlatform().get_package_dir("tool-openocd-at32"))
    args = [env.subst("$UPLOADER"), "-s", str(package / "scripts"),
            "-f", "interface/atlink.cfg", "-f", "target/at32f421xx.cfg"]
    for command in commands:
        args.extend(["-c", command])
    subprocess.run(args, check=True, timeout=20)


env.AddCustomTarget("check_board", "$BUILD_DIR/${PROGNAME}.elf", check_board,
                    title="Check running firmware via AT-Link")
