// Prints "id x y width height" of the on-screen window owned by the pid; exit 1 if none (hidden).
import CoreGraphics
let pid = Int(CommandLine.arguments[1])!
for w in CGWindowListCopyWindowInfo(.optionOnScreenOnly, 0) as! [[String: Any]]
where w["kCGWindowOwnerPID"] as! Int == pid {
    let b = w["kCGWindowBounds"] as! [String: Any]
    let height = b["Height"] as! Int
    if height >= 30 && height != 33 {  // 33 is the menu-bar strip macOS gives every app
        print(w["kCGWindowNumber"]!, b["X"]!, b["Y"]!, b["Width"]!, height)
        exit(0)
    }
}
exit(1)
