module XyceSolver_jll

# Local development JLL shim until a real artifact-backed JLL is published.
using Libdl

const _MODULE_ENV = "JYCE_XYCESOLVER_JULIA_LIB"
const _ROOT_ENV = "JYCE_XYCESOLVER_ROOT"

function _module_name()
    return "xycesolver_julia." * Libdl.dlext
end

function _default_from_root()
    root = get(ENV, _ROOT_ENV, "")
    isempty(root) && return String[]
    return [
        joinpath(root, "lib", _module_name()),
        joinpath(root, "build", _module_name()),
    ]
end

function _default_monorepo_candidates()
    return [
        joinpath(@__DIR__, "..", "..", "XyceSolver", "build", _module_name()),
        joinpath(@__DIR__, "..", "..", "XyceSolver", "lib", _module_name()),
    ]
end

function _resolve_module_path()
    explicit = get(ENV, _MODULE_ENV, "")
    if !isempty(strip(explicit))
        return explicit
    end

    for candidate in vcat(_default_from_root(), _default_monorepo_candidates())
        if isfile(candidate)
            return candidate
        end
    end

    return ""
end

const xycesolver_julia = _resolve_module_path
const libxycesolver_julia = _resolve_module_path

end # module XyceSolver_jll
