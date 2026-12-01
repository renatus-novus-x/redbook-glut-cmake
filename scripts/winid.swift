import CoreGraphics
let target = CommandLine.arguments.count > 1 ? CommandLine.arguments[1] : ""
var best: (num: Int, area: Int) = (0, -1)
if let list = CGWindowListCopyWindowInfo([.optionAll], kCGNullWindowID) as? [[String: Any]] {
  for w in list {
    guard let owner = w[kCGWindowOwnerName as String] as? String, owner == target,
          let layer = w[kCGWindowLayer as String] as? Int, layer == 0,
          let num = w[kCGWindowNumber as String] as? Int,
          let b = w[kCGWindowBounds as String] as? [String: Any],
          let width = b["Width"] as? Double, let height = b["Height"] as? Double else { continue }
    let area = Int(width * height)
    if area > best.area { best = (num, area) }
  }
}
if best.num > 0 { print(best.num) }
