-- Editor settings, and F5 in VS Code. This does not alter the projects or the Linux harness.
newoption {
    trigger = "linux-harness",
    description = "Match the Linux TutorialHarness shims and Debug define (vscode only)"
}
newoption {
    trigger = "linux-harness-dir",
    value = "path",
    description = "Use a root-relative or absolute external TutorialHarness directory (vscode only)"
}

-- F5 repeats the options of the last run. After a change of branch this one may be unknown here, and Premake would stop.
if not premake.option.get("tutorial-tests") then
    newoption { trigger = "tutorial-tests", description = "Generate the test projects (this branch has none)" }
end

local harnessMode = _OPTIONS["linux-harness"] or _OPTIONS["linux-harness-dir"]
if harnessMode and (_ACTION ~= "vscode" or os.target() ~= "linux") then
    error("--linux-harness requires the vscode action targeting Linux.")
end

local architectures = { x86_64 = "x64", x86 = "x86", ARM = "arm", AARCH64 = "arm64" }
local compilerCache = {}

-- Visual Studio 2022 if it is there, or else the newest later one, whose own toolset the build must then name.
local function find_visual_studio()
    local vswhere = path.join(os.getenv("ProgramFiles(x86)") or "",
        "Microsoft Visual Studio/Installer/vswhere.exe")
    if not os.isfile(vswhere) then return nil end
    for _, known in ipairs({ { versions = "[17.0,18.0)" }, { versions = "18.0", toolset = "v145" } }) do
        local output = os.outputof('""' .. vswhere ..
            '" -latest -version "' .. known.versions .. '" -products *' ..
            ' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64' ..
            ' -property installationPath"') or ""
        local installation = output:match("([^\r\n]+)")
        if installation then return installation, known.toolset end
    end
end

local function find_msvc_compiler(cfg)
    local installation = find_visual_studio()
    if not installation then return nil end
    local versionFile = io.open(path.join(installation,
        "VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt"), "r")
    if not versionFile then return nil end
    local version = (versionFile:read("*l") or ""):match("^%s*(.-)%s*$")
    versionFile:close()
    local candidate = path.join(installation,
        "VC/Tools/MSVC/" .. version .. "/bin/Hostx64/" .. architectures[cfg.architecture] .. "/cl.exe")
    if version ~= "" and os.isfile(candidate) then
        return path.translate(candidate, "/")
    end
end

local function find_compiler(cfg, tools, language)
    local name = tools.gettoolname(cfg, language)
    if os.host() ~= cfg.system then return name end
    local key = cfg.system .. "/" .. cfg.architecture .. "/" .. name
    if compilerCache[key] then return compilerCache[key] end
    if tools == premake.tools.msc then
        compilerCache[key] = find_msvc_compiler(cfg) or name
        return compilerCache[key]
    end
    local executable = name
    if cfg.system == "windows" and path.getextension(executable) ~= ".exe" then
        executable = executable .. ".exe"
    end
    local directory = os.pathsearch(executable, os.getenv("PATH") or "")
    if directory and directory ~= "" then
        compilerCache[key] = path.translate(path.join(directory, executable), "/")
    else
        compilerCache[key] = name
    end
    return compilerCache[key]
end

local function is_vendor(cfg)
    if cfg.warnings == "Off" then return true end
    for _, node in ipairs(cfg.project._.files) do
        if not path.getrelative(cfg.workspace.basedir, node.abspath):match("^Vendor/") then
            return false
        end
    end
    return true
end

local function settings(cfg, harnessDir, isC)
    if not cfg.architecture then error('premake5.lua sets no architecture: architecture "x86_64" belongs in its workspace.') end
    local tools, version = premake.tools.canonical(cfg.toolset)
    local kind = tools == premake.tools.msc and "msvc"
        or tools == premake.tools.gcc and "gcc" or tools == premake.tools.clang and "clang"
    local architecture = architectures[cfg.architecture]
    if (cfg.system ~= "windows" and cfg.system ~= "linux") or not architecture
        or not kind or (kind == "msvc" and (cfg.system ~= "windows" or (version and version ~= "v143"))) then
        error("Unsupported VS Code target: " .. tostring(cfg.system) .. "/" ..
            tostring(cfg.architecture) .. "/" .. tostring(cfg.toolset))
    end
    local defs = table.arraycopy(cfg.defines)
    local includes = table.arraycopy(cfg.includedirs)
    local flags = table.join(isC and tools.getcflags(cfg) or tools.getcxxflags(cfg), cfg.buildoptions)
    if kind == "msvc" then
        local runtime = premake.config.getruntime(cfg)
        if (runtime and runtime:find("Debug$")) or table.contains(flags, "/MDd") or table.contains(flags, "/MTd") then
            table.insert(defs, "_DEBUG")
        end
        if cfg.characterset == "Unicode" or cfg.characterset == "Default" then
            table.insert(defs, "UNICODE")
            table.insert(defs, "_UNICODE")
        elseif cfg.characterset == "MBCS" then
            table.insert(defs, "_MBCS")
        end
    end
    if harnessDir and not is_vendor(cfg) then
        table.insert(includes, path.join(harnessDir, "shims"))
        if cfg.buildcfg == "Debug" then table.insert(defs, "_DEBUG") end
    end
    return { compiler = find_compiler(cfg, tools, isC and "cc" or "cxx"), flags = flags,
        defines = defs, includes = includes, mode = cfg.system .. "-" .. kind .. "-" .. architecture,
        msvc = kind == "msvc" }
end

-- Premake file configurations contain only per-file settings; merge them over
-- the baked project configuration, preserving each project's own include list.
local function file_settings(cfg, filecfg)
    return setmetatable({}, { __index = function(_, key)
        local value = filecfg[key]
        if value == nil then return cfg[key] end
        local field = premake.field.get(key)
        if field and premake.field.merges(field) then
            return premake.field.merge(field, table.deepcopy(cfg[key] or {}), value)
        end
        return value
    end })
end

local function arguments(cfg, source, state)
    local args = table.join({ state.compiler }, state.flags)
    local function add(flag, values)
        for _, value in ipairs(values) do table.insert(args, flag); table.insert(args, value) end
    end
    add(state.msvc and "/D" or "-D", state.defines)
    add(state.msvc and "/U" or "-U", cfg.undefines)
    add(state.msvc and "/I" or "-I", state.includes)
    add(state.msvc and "/external:I" or "-isystem", cfg.externalincludedirs)
    add(state.msvc and "/FI" or "-include", cfg.forceincludes)
    if not state.msvc then add("-idirafter", cfg.includedirsafter) end
    table.insert(args, state.msvc and "/c" or "-c")
    table.insert(args, source)
    return args
end

-- VS Code watches these files, so one that would not change is left alone.
local function write_json(filename, value, comment)
    os.mkdir(path.getdirectory(filename))
    local result, message = os.writefile_ifnotequal((comment or "") .. json.encode_pretty(value) .. "\n", filename)
    if result < 0 then error(message) end
end

local function generate_vscode_settings(wks)
    local harnessDir
    if harnessMode then
        harnessDir = path.getabsolute(_OPTIONS["linux-harness-dir"] or "Tests/TutorialHarness", wks.basedir)
        if not os.isfile(path.join(harnessDir, "shims/windows.h")) then
            error("Linux harness directory is missing shims/windows.h: " .. harnessDir)
        end
    end
    local fallback = premake.workspace.findproject(wks, "PillowFortEngine")
    if not fallback then error("VS Code settings require the PillowFortEngine project.") end
    local configurations, databases = {}, {}
    for cfg in premake.project.eachconfig(fallback) do
        local state = settings(cfg, harnessDir, false)
        local filename = path.join(wks.basedir, "Build/IntelliSense", cfg.buildcfg, "compile_commands.json")
        databases[cfg.buildcfg] = { filename = filename, entries = {} }
        table.insert(configurations, { name = cfg.buildcfg, compilerPath = state.compiler,
            compilerArgs = state.flags, intelliSenseMode = state.mode, cppStandard = cfg.cppdialect:lower(),
            includePath = table.join(state.includes, cfg.externalincludedirs), defines = state.defines,
            compileCommands = "${workspaceFolder}/Build/IntelliSense/" .. cfg.buildcfg .. "/compile_commands.json" })
    end
    for prj in premake.workspace.eachproject(wks) do
        if prj.language == "C" or prj.language == "C++" then
            for cfg in premake.project.eachconfig(prj) do
                local database = databases[cfg.buildcfg]
                if database and not (harnessDir and prj.name == "GLFW") then
                    for _, node in ipairs(prj._.files) do
                        local ext = path.getextension(node.abspath):lower()
                        local fcfg = premake.fileconfig.getconfig(node, cfg)
                        if (ext == ".c" or ext == ".cpp" or ext == ".cc" or ext == ".cxx") and fcfg
                            and not fcfg.excludefrombuild and fcfg.buildaction ~= "None"
                            and fcfg.buildaction ~= "Copy" and not premake.fileconfig.hasCustomBuildRule(fcfg) then
                            local effective = file_settings(cfg, fcfg)
                            local isC = effective.compileas == "C" or (effective.compileas ~= "C++" and ext == ".c")
                            local state = settings(effective, harnessDir, isC)
                            table.insert(database.entries, { file = node.abspath, directory = wks.basedir,
                                arguments = arguments(effective, node.abspath, state) })
                        end
                    end
                end
            end
        end
    end
    -- Resolve and validate every configuration before replacing generated files.
    for _, database in pairs(databases) do
        table.sort(database.entries, function(a, b) return a.file < b.file end)
        write_json(database.filename, #database.entries > 0 and database.entries or json.decode("[]"))
    end
    write_json(path.join(wks.basedir, ".vscode/c_cpp_properties.json"), { configurations = configurations, version = 4 })
    print("Generated VS Code settings and Debug, Release, Dist compilation databases")
end

-- What F5 and Ctrl+Shift+B do in VS Code. Names, folders and debugargs are those of premake5.lua. The first task repeats
-- this run of Premake with its options, so a new source file comes along, and test projects that are in stay in.
local function generate_vscode_launch(wks)
    local prj = wks.startproject and premake.workspace.findproject(wks, wks.startproject)
    for candidate in premake.workspace.eachproject(wks) do
        if not prj and candidate.kind == "ConsoleApp" then prj = candidate end
    end
    local installation, toolset = find_visual_studio()
    if not prj or not installation then
        print("No F5 for VS Code: that needs a ConsoleApp, and Visual Studio 2022 or 2026 with " ..
            "\"Desktop development with C++\"")
        return
    end

    -- Premake hands some tokens over as Visual Studio's macros, which VS Code does not know. These are the two folders;
    -- %{prj.name} and five more would stay as they are.
    local function plain(text)
        return (text:gsub("%$%((%a+)%)", { SolutionDir = wks.location, ProjectDir = prj.location }))
    end
    local function in_folder(filename)
        local relative = path.getrelative(wks.basedir, plain(filename))
        if relative == "." then return "${workspaceFolder}" end
        -- absolute if the two folders have nothing in common
        return path.isabsolute(relative) and relative or "${workspaceFolder}/" .. relative
    end
    -- Visual Studio gets debugargs as one line, so the same line is cut into words here: '"USD viewer"' is one of them.
    local function words(list)
        local line = plain(table.concat(list, " ")):gsub('"([^"]*)"', function(quoted) return (quoted:gsub(" ", "\0")) end)
        local result = {}
        for word in line:gmatch("%S+") do table.insert(result, (word:gsub("\0", " "))) end
        return result
    end
    -- VS Code keeps one error for each place and code. glslc names no column, so the word that it quotes serves as the code.
    local function matcher(source, regexp, severity)
        return { owner = source, source = source, fileLocation = { "autoDetect", "${workspaceFolder}" },
            pattern = { regexp = regexp, file = 1, line = 2, severity = severity, message = severity and 4 or 3, code = severity and 5 } }
    end

    -- MSBuild's name for a project in a solution: with its group, and _ for some characters.
    local target = ((prj.group or "") .. "/" .. prj.name):gsub("^/", ""):gsub("/", "\\"):gsub("[%%$@;.()']", "_")
    local tasks = { {
        label = "Generate projects", type = "process",
        command = in_folder(_PREMAKE_COMMAND), args = _ARGV, options = { cwd = in_folder(_WORKING_DIR) },
        presentation = { clear = true, showReuseMessage = false },
        problemMatcher = matcher("premake", [[^Error: (?:.*?/)?((?:Scripts/)?[^/]+\.lua):(\d+): (.*)$]])   -- Premake shortens long paths
    } }
    local configurations = {}
    for cfg in premake.project.eachconfig(prj) do
        local name  = cfg.name:gsub("|", " ")   -- with the platform, if the workspace has platforms
        local build = "Build " .. name
        table.insert(tasks, {
            label = build, type = "process", dependsOn = "Generate projects",
            command = path.translate(path.join(installation, "MSBuild/Current/Bin/MSBuild.exe"), "/"),
            -- One compiler at a time. ForceNoAlign: MSBuild would break its lines at the terminal's width, errors too.
            args = table.join({ in_folder(premake.filename(wks, ".sln")), "/t:" .. target,
                "/p:Configuration=" .. cfg.buildcfg, "/p:Platform=" .. premake.vstudio.solutionPlatform(cfg),
                "/nologo", "/v:minimal", "/clp:ForceNoAlign", "/m:1", "/nr:false", "/p:CL_MPCount=1",
                "/p:UseMultiToolTask=true", "/p:MultiProcMaxCount=1", "/p:EnforceProcessCountAcrossBuilds=true" },
                toolset and { "/p:PlatformToolset=" .. toolset } or {}),
            group = { kind = "build", isDefault = #configurations == 0 },
            presentation = { showReuseMessage = false },
            problemMatcher = { "$msCompile",
                matcher("glslc", [[^\s*(.+\.(?:glsl|h)):(\d+): (error|warning): (('[^']*')?.*)$]], 3) }
        })
        table.insert(configurations, {
            name = prj.name .. " (" .. name .. ")", type = "cppvsdbg", request = "launch",
            preLaunchTask = build, program = in_folder(cfg.buildtarget.abspath), args = words(cfg.debugargs),
            cwd = in_folder(cfg.debugdir or wks.basedir), console = "integratedTerminal"
        })
    end

    local comment = "// Premake writes this file with the projects (Scripts/VSCode.lua). Change premake5.lua, not this.\n"
    write_json(path.join(wks.basedir, ".vscode/tasks.json"), { version = "2.0.0", tasks = tasks }, comment)
    write_json(path.join(wks.basedir, ".vscode/launch.json"),
        { version = "0.2.0", configurations = configurations }, comment)
    print("Generated VS Code tasks and F5 for " .. prj.name)
end

newaction {
    trigger = "vscode",
    description = "Generate VS Code C/C++ IntelliSense settings only",
    valid_kinds = { "StaticLib", "ConsoleApp" },
    valid_languages = { "C", "C++" },
    valid_tools = { cc = { "gcc", "clang", "msc" } },
    toolset = os.target() == "windows" and "msc-v143" or "gcc",
    onWorkspace = generate_vscode_settings
}

if _ACTION == "vs2022" then
    premake.override(premake.action.get("vs2022"), "onWorkspace", function(base, wks)
        base(wks)
        generate_vscode_settings(wks)
        generate_vscode_launch(wks)
    end)
end
