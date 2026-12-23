import ABS
import Lean

/-! Read the imported environment, including private and unindexed helpers.
    Share the visited set across roots for the same traversal as #print axioms. -/
open Lean

set_option maxHeartbeats 0 in
run_cmd do
  let env ← getEnv
  let mut roots : Array Name := #[]
  for mod in env.header.modules, data in env.header.moduleData do
    unless (`ABS).isPrefixOf mod.module do continue
    IO.println s!"module\t{mod.module}"
    for c in data.constants do
      roots := roots.push c.name
      let kind := match c with
        | .thmInfo _ => "theorem"
        | .defnInfo _ | .inductInfo _ => "definition"
        | _ => "other"
      if kind != "other" && (`ABS).isPrefixOf c.name then
        IO.println s!"decl\t{c.name}\t{kind}\t{hash c.type}"
  let walk : CollectAxioms.M Unit := roots.forM CollectAxioms.collect
  let (_, state) := (walk.run env).run {}
  for ax in state.axioms do
    unless #[`propext, `Classical.choice, `Quot.sound].contains ax do
      throwError "unapproved axiom: {ax}"
  IO.println s!"checked {roots.size} project constants, axioms {state.axioms}"
