(module
  (func $callback (import "" "callback"))
  (func (export "run") (call $callback))
)