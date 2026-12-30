# 02 — Instance, Device, and Queues

**Goal:** a window, and a `VulkanInstance` that picks a GPU and prints its name,
with validation enabled and no leaks at shutdown. You set up the classes yourself,
and run them before the chapter ends.

**ROADMAP:** step 3, and step 2's window (section 4).

**Module:** `VulkanGraphics`, namespace `pf::vulkan_graphics`.

**Orientation:** if you last used Vulkan some time ago, read the index's
[mental model, in one page](../VulkanTutorial.md#the-mental-model-in-one-page)
first. Its first two ideas (create-info, then handle, then destroy; and parent
handles tracked apart from ownership and use) are what this chapter turns into
code.

**Prerequisites:** Chapter 1, built and running. This chapter adds six files, so
regenerate before you build
([Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace)).

---

## The shape of this chapter

Five objects, created in this order and destroyed in exactly the reverse:

```text
VkInstance                 which API version, which layers, which instance extensions
  VkDebugUtilsMessengerEXT where validation messages go
  VkSurfaceKHR             the GLFW window, wrapped, so we can ask about presentation
  VkPhysicalDevice         chosen, never created
  VkDevice                 + VkQueue handles
```

Each one needs something above it to exist first, which is why the order is
forced rather than stylistic: the messenger is created *from* the instance, the
surface wraps a window *for* an instance, "can this queue present to this
surface" is a question you cannot ask before the surface exists, and the device
is created from the physical device you picked using that answer. The one free
choice is the messenger's place, and it goes second so that it reports on every
step after the instance.

**Do the window first.** It is ROADMAP's step 2, it needs no Vulkan, and it is the first
thing you can run: write section 0's result type, then the window module of section 4,
and come back here with a program that opens a window. The five objects then go into
that program. (Have you begun `VulkanInstance` already? It may stay half-written, as long
as it compiles: nothing uses it yet.)

### Set up the class: `VulkanInstance`

One class owns all five. **Write its declaration before you open the one below**, in
`Source/PillowFort/VulkanGraphics/VulkanInstance.h`, inside
`namespace pf::vulkan_graphics`. The table above and one run of the program are
enough to work it out:

- An object starts out empty. Then it is handed the `GLFWwindow*`, whether
  validation is wanted, and part of a GPU's name, which is empty unless the user
  asked for one.
- It takes the five steps, in the table's order. Each of them can fail, for a
  reason the user should get to read.
- Validation may be wanted and not be there, on a PC without the Vulkan SDK. Then it
  goes on without, skips the messenger, and has to remember that.
- Chapters 3 to 8 borrow the instance, the physical device, the device, the
  surface, the graphics queue, and the index of that queue's family.
- At the end it destroys what it made, also after a start that failed halfway.

Decide as you write:

1. After a start that failed halfway, how does it know what there is to destroy?
2. Which of the handles do you destroy yourself, and which not?
3. What goes wrong if somebody copies the object?

A step returns section 0's `InitializationResult`, from
`PillowFort/ErrorReporting/InitializationResult.h`. Later chapters call `Initialize`,
`Shutdown`, `Instance`, `PhysicalDevice`, `Device`, `Surface`, `GraphicsQueue` and
`GraphicsFamily`, so keep those names. The sections below call the five steps
`CreateInstance`, `CreateMessenger`, `CreateSurface`, `SelectPhysicalDevice` and
`CreateDevice`.

<details>
<summary>One way to set it up: <code>VulkanInstance.h</code></summary>

```cpp
class VulkanInstance
{
public:
    VulkanInstance() = default;
    VulkanInstance(const VulkanInstance&) = delete;
    VulkanInstance& operator=(const VulkanInstance&) = delete;

    // The window comes from the Window module. We borrow it; we do not own it.
    // preferredGpu is part of a device name ("RTX", "Radeon"), from the command
    // line in Chapter 05; empty means choose automatically. Section 5.
    InitializationResult Initialize(GLFWwindow* window, bool enableValidation,
                                    std::string_view preferredGpu);

    // Safe after a failed or partial Initialize: every handle is checked.
    void Shutdown();

    // What Chapters 03-08 borrow. Valid only after Initialize succeeds.
    VkInstance       Instance() const       { return m_instance; }
    VkPhysicalDevice PhysicalDevice() const { return m_physicalDevice; }
    VkDevice         Device() const         { return m_device; }
    VkSurfaceKHR     Surface() const        { return m_surface; }
    VkQueue          GraphicsQueue() const  { return m_graphicsQueue; }
    uint32_t         GraphicsFamily() const { return m_graphicsFamily; }

private:
    InitializationResult CreateInstance(bool enableValidation);  // sections 1-2
    InitializationResult CreateMessenger();                      // section 3
    InitializationResult CreateSurface(GLFWwindow* window);      // section 4
    InitializationResult SelectPhysicalDevice(std::string_view preferredGpu);   // section 5
    InitializationResult CreateDevice();                         // section 6

    VkInstance               m_instance       = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT m_messenger      = VK_NULL_HANDLE;
    VkSurfaceKHR             m_surface        = VK_NULL_HANDLE;
    VkPhysicalDevice         m_physicalDevice = VK_NULL_HANDLE;   // not destroyed
    VkDevice                 m_device         = VK_NULL_HANDLE;
    VkQueue                  m_graphicsQueue  = VK_NULL_HANDLE;   // not destroyed
    uint32_t                 m_graphicsFamily = VK_QUEUE_FAMILY_IGNORED;

    // What we actually got, which is not always what was asked for: a Debug
    // build on a machine without the SDK asks for validation and gets none.
    bool                     m_validationEnabled = false;
};
```

- **Every handle starts out as `VK_NULL_HANDLE`**, and `Shutdown` checks each one, so
  it is safe after any failure. The work itself goes into `Initialize` and not into the
  constructor, because a function can say what went wrong.
- **Two handles are not destroyed.** The physical device is chosen, not created,
  and a queue goes with its device.
- **Copying is deleted.** A copy would hold the same handles, and both objects
  would destroy them. Deleting the copy rules out an implicit move as well, and it
  takes away the default constructor, which is why that is asked for again. The
  window, the swapchain and the renderer follow the same rule. A struct that only
  *borrows* handles, such as Chapter 8's `VulkanContext`, may be copied.
- **`m_validationEnabled`** says what you got, not what was asked for.
- **No destructor calls `Shutdown`.** `main` writes out the order at the end by hand,
  because the window has to outlive the surface. A destructor that calls it does no
  harm: a second `Shutdown` finds only empty handles.

Every C++ header in this guide starts with `#pragma once`, whether or not its
listing prints it. (A header that shaders include too, from Chapter 8, section 8
on, has the `#ifndef` guard its listing prints instead.) This one needs only
`InitializationResult.h`, `<vulkan/vulkan.h>`, `<string_view>`, and, above the
namespace, the forward declaration `struct GLFWwindow;`, so that nothing including
it drags in GLFW. (Inside the namespace it would declare a type of its own, which
GLFW's functions reject.) The `.cpp` includes the real `<GLFW/glfw3.h>`.

</details>

Where the two differ only in taste, keep yours. The code below uses the names of
the folded one: rename yours, or change the code as you type it.

`Initialize` is then just the order, made literal — each step bailing out with
a message rather than continuing into a cascade of failures:

```cpp
InitializationResult VulkanInstance::Initialize(GLFWwindow* window, bool enableValidation,
                                                std::string_view preferredGpu)
{
    if (auto result = CreateInstance(enableValidation); !result) { return result; }
    if (m_validationEnabled)
    {
        if (auto result = CreateMessenger(); !result) { return result; }
    }
    if (auto result = CreateSurface(window);  !result) { return result; }
    if (auto result = SelectPhysicalDevice(preferredGpu); !result) { return result; }
    if (auto result = CreateDevice();         !result) { return result; }

    return InitializationResult::success();
}
```

**Read that as the table of contents for the rest of the chapter.** Most code
blocks below belong to one of those five functions, or to a helper that one of
them calls. Each section says which.

If `Initialize` fails, the caller still calls `Shutdown` — whatever was created
before the failing step needs destroying, and section 8's `Shutdown` checks each
handle for exactly that reason.

### Where everything lands in the .cpp

Not all of it is a member. Eight helpers are plain file-scope functions above the
namespace block — Vulkan calls `debugCallback` through a raw function pointer,
which rules out an ordinary (non-static) member, and none of the eight needs
access to the class, so none of them belongs in the header. The whole
file, in order, each `static` above its first use:

```text
VulkanInstance.cpp
  includes                                            section 1
  static debugCallback(...)                           section 3
  static makeMessengerInfo()                          section 3
  static isLayerAvailable(name)                       section 1
  static isInstanceExtensionAvailable(name, layer)    section 1
  static hasDeviceExtension(device, name)             section 5
  static hasRequiredFeatures(device)                  section 5
  struct QueueFamilySelection                         section 5
  static selectQueueFamilies(device, surface)         section 5
  static rejectionReason(device, surface)             section 5
  namespace pf::vulkan_graphics {
      the members, in section order: Initialize (above), sections 1-6, Shutdown last
  }
```

Two things that are *not* in this chapter, so you are not waiting for them:
the swapchain (Chapter 3, and it needs the surface and device from here), and
anything that draws (Chapter 5). Nothing here puts a pixel on screen. The
payoff is that from here on, mistakes get *reported* instead of silently
producing a black window.

---

## 0. The result type every step returns

The roadmap's convention is that constructors do not perform fallible GPU
initialization — a separate `Initialize()` returns a descriptive result, and
unsupported hardware is *reported*, not asserted and not thrown. Every one of
the five steps above returns this, and so does every fallible setup function
in the rest of the book, from each class's `initialize` to a demo's `Setup`
(Chapter 9), so it is worth writing before the first one needs it.

**Set up the class: `InitializationResult`**, in
`Source/PillowFort/ErrorReporting/InitializationResult.h`, outside any namespace. Work
it out from the way it is used. A step ends with one of these two:

```cpp
return InitializationResult::success();
return InitializationResult::failure(std::format("vkCreateInstance failed: {}", name));
```

Whoever called it writes this, and at the top of the chain somebody logs the reason,
which `Log::error` takes as a `const char*`:

```cpp
if (auto result = step(); !result) { return result; }
Log::error(result.message());
```

Can it keep the message as a `const char*`, when `std::format` has only just built it? And
how do you allow `if (result)`, but not `bool ok = result;`, which would lose the message
without a word?

<details>
<summary>One way to set it up: <code>InitializationResult.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Diagnostic result from a fallible setup, data update, or recording operation
/// @copyright (C) Gary 2026
///========================================================

#pragma once

#include <string>
#include <utility>

class InitializationResult {
public:
    static InitializationResult success() { return { true, {} }; }
    static InitializationResult failure(std::string message) {
        return { false, std::move(message) };
    }

    // explicit: `if (result)` works, `bool ok = result` does not compile.
    explicit operator bool() const { return m_succeeded; }
    const char* message() const { return m_message.c_str(); }

private:
    InitializationResult(bool succeeded, std::string message)
        : m_succeeded(succeeded), m_message(std::move(message)) {}

    bool        m_succeeded = false;
    std::string m_message;
};
```

- **It owns the message**, a `std::string`. A `const char*` into the text that
  `std::format` built would point at nothing by the time somebody reads it.
- **The conversion is `explicit`.** A condition may still use it.
- **The constructor is private**, so that every result says in words which of the two
  it is.

</details>

The message should carry the values that make it useful: which layer was missing,
which device was rejected and why. A failure message that does not name the thing that
failed costs you the debugging session it was supposed to save.

Initialization is its first use, which gives the type its name. Later chapters
use the same result for fallible data writes, settings updates and frame
recording. Each caller checks it and defines the recovery or frame-failure
boundary; returning a failure does not automatically roll back earlier work.

---

## 1. The instance

**This is `CreateInstance`, first half.** It gathers the three things
`vkCreateInstance` needs — the API version you are coding against, the layers
you want, and the instance-level extensions you need. Section 2 assembles them
and makes the call; the function is not finished until you have read both.

Two terms first. A **layer** is a library the loader inserts between your
calls and the driver; the validation layer checks every call against the
specification and reports what it finds through the messenger in section 3. An
**extension** adds functions and types the core API does not have. Instance
extensions are the ones that exist before any GPU is chosen: here, the ones
that let Vulkan draw into a window, and the messenger itself.

```cpp
// Source/PillowFort/VulkanGraphics/VulkanInstance.cpp
#include "PillowFort/VulkanGraphics/VulkanInstance.h"

#include "PillowFort/ErrorReporting/DebugBreak.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/ErrorReporting/Log.h"

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>   // after vulkan.h: glfwCreateWindowSurface is only declared
                          // when GLFW sees the Vulkan headers already included

#include <vulkan/vk_enum_string_helper.h>   // string_VkResult, for error messages

#include <cstring>   // std::strcmp, for the layer and extension checks
#include <format>    // std::format, for error messages
#include <string>    // the device-rejection list in section 5
#include <string_view>
#include <vector>

// The static helpers go here, above the namespace: debugCallback and
// makeMessengerInfo from section 3, isLayerAvailable and isInstanceExtensionAvailable from section 1, and the
// device-selection helpers from section 5. See "Where everything lands" above.

namespace pf::vulkan_graphics {

InitializationResult VulkanInstance::CreateInstance(bool enableValidation)
{
    const VkApplicationInfo applicationInfo{
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName   = "SandboxGame",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0),
        .pEngineName        = "PillowFort",
        .engineVersion      = VK_MAKE_VERSION(0, 1, 0),
        .apiVersion         = VK_API_VERSION_1_3,
    };

    // GLFW knows which surface extensions this platform needs.
    // On Windows this is VK_KHR_surface + VK_KHR_win32_surface.
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    if (glfwExtensions == nullptr)
    {
        return InitializationResult::failure(
            "GLFW reports no Vulkan surface extensions. No installed driver supports presentation.");
    }

    std::vector<const char*> instanceExtensions(glfwExtensions,
                                                glfwExtensions + glfwExtensionCount);
    std::vector<const char*> layers;
    for (const char* extension : instanceExtensions)
    {
        if (!isInstanceExtensionAvailable(extension))
        {
            return InitializationResult::failure(std::format("Required presentation extension {} is unavailable.", extension));
        }
    }

    // Ask for validation only if it is actually installed. isLayerAvailable is
    // below; on a machine without the SDK this branch simply does not fire and
    // you get a working Debug build instead of VK_ERROR_LAYER_NOT_PRESENT.
    // Everything downstream - the pNext chain in section 2, the messenger in
    // section 3 - keys off this member, not off what was requested.
    const bool validationLayerAvailable = enableValidation && isLayerAvailable("VK_LAYER_KHRONOS_validation");
    m_validationEnabled = validationLayerAvailable;

    if (m_validationEnabled)
    {
        constexpr const char* validationLayer = "VK_LAYER_KHRONOS_validation";
        const bool debugUtils = isInstanceExtensionAvailable(VK_EXT_DEBUG_UTILS_EXTENSION_NAME)
            || isInstanceExtensionAvailable(VK_EXT_DEBUG_UTILS_EXTENSION_NAME, validationLayer);
        const bool layerSettings = isInstanceExtensionAvailable(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME)
            || isInstanceExtensionAvailable(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME, validationLayer);
        if (!debugUtils || !layerSettings)
        {
            // Keep the existing no-SDK fallback, but do not label this weaker run
            // as verified synchronization validation. Native verification rejects
            // the same diagnostic it uses when the layer itself is missing.
            Log::warning("Validation requires VK_EXT_debug_utils and VK_EXT_layer_settings; an installed dependency is missing. Continuing without validation.");
            m_validationEnabled = false;
        }
    }

    if (m_validationEnabled)
    {
        instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        // Provided by the validation layer itself; required before section 2
        // may chain VkLayerSettingsCreateInfoEXT.
        instanceExtensions.push_back(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
        layers.push_back("VK_LAYER_KHRONOS_validation");
    }
    else if (enableValidation && !validationLayerAvailable)
    {
        Log::warning("VK_LAYER_KHRONOS_validation not installed. Continuing without validation.");
    }

    // >>> Section 2 continues this function here: build the pNext chain,
    //     call vkCreateInstance, and check its VkResult. <<<
}

} // namespace pf::vulkan_graphics
```

The next section fills in `m_instance`, and ends this function with success or with
the `VkResult` that failed. `enableValidation` comes from the caller. Your `main`
passes `true` at the end of this chapter; Chapter 4's `VulkanRenderer` passes `true`
when `PF_VULKAN_VALIDATION` is defined, which Chapter 1's premake does in Debug only.

Two things worth pausing on.

**`apiVersion` is a promise, not a request.** It names the highest version
you will use, and the validation layer holds you to that version's rules. It
does not check the GPU: a Vulkan 1.1 or later implementation must not return
`VK_ERROR_INCOMPATIBLE_DRIVER` for any `apiVersion`, so asking for 1.3 on a
machine whose only GPU exposes 1.2 still creates the instance. The GPU's own
version is `VkPhysicalDeviceProperties::apiVersion`, which is why section 5's first
question checks it and rejects the device with a reason — a clear error instead
of undefined behavior at the first `vkCmdBeginRendering`.

Your SDK headers are 1.4, so `VK_API_VERSION_1_4` is available. **Stay on 1.3.**
Everything the roadmap needs is 1.3 core, 1.4 drivers are less universally
deployed, and 1.4's headline features (`maintenance5`/`6`, `pushDescriptor` in
core, `hostImageCopy`) are conveniences you will not miss. Bumping later means
changing this line and section 5's version check together.

**Always enumerate before you request.** Asking for a layer that is not
installed fails instance creation with `VK_ERROR_LAYER_NOT_PRESENT`, and that
result code does not tell you which layer. On a machine without the SDK —
which is most machines other than a Vulkan developer's — this turns your Debug
build into one that refuses to start. Check first and degrade gracefully:

```cpp
// File scope, above the namespace block. Needs nothing from the class.
static bool isLayerAvailable(const char* name)
{
    for (unsigned attempt = 0; attempt < 3; ++attempt)
    {
        uint32_t count = 0;
        if (vkEnumerateInstanceLayerProperties(&count, nullptr) != VK_SUCCESS || count == 0) { return false; }
        std::vector<VkLayerProperties> available(count);
        const VkResult result = vkEnumerateInstanceLayerProperties(&count, available.data());
        if (result == VK_INCOMPLETE) { continue; }
        if (result != VK_SUCCESS) { return false; }
        available.resize(count);
        for (const VkLayerProperties& layer : available)
        {
            if (std::strcmp(layer.layerName, name) == 0) { return true; }
        }
        return false;
    }
    return false;
}

// Explicit-layer extensions do not appear in the global (nullptr-layer) query.
static bool isInstanceExtensionAvailable(const char* name, const char* layer = nullptr)
{
    for (unsigned attempt = 0; attempt < 3; ++attempt)
    {
        uint32_t count = 0;
        if (vkEnumerateInstanceExtensionProperties(layer, &count, nullptr) != VK_SUCCESS || count == 0) { return false; }
        std::vector<VkExtensionProperties> available(count);
        const VkResult result = vkEnumerateInstanceExtensionProperties(layer, &count, available.data());
        if (result == VK_INCOMPLETE) { continue; }
        if (result != VK_SUCCESS) { return false; }
        available.resize(count);
        for (const VkExtensionProperties& extension : available)
        {
            if (std::strcmp(extension.extensionName, name) == 0) { return true; }
        }
        return false;
    }
    return false;
}
```

This **enumerate-count-then-enumerate-again** pattern is everywhere in Vulkan.
Call with `pProperties == nullptr` to get the count, size a vector, call again
to fill it. This chapter writes it five times — layers, instance extensions, device extensions,
queue families, physical devices — and leaves each one spelled out, so the
Vulkan call in it stays in view.

The second helper checks extensions separately for the loader/driver and for
an explicitly enabled layer. A query with `pLayerName == nullptr` does not
list extensions supplied only by `VK_LAYER_KHRONOS_validation`. Both helpers
check their results. When the answer is `VK_INCOMPLETE` they try again, at
most three times in all, because an installed layer can change between the count and fill calls. A missing
presentation extension fails startup; missing optional validation dependencies
take the same visible fallback as a missing layer. Such a run is usable, but
cannot satisfy the later validation checks.

---

## 2. Catching errors during instance creation

**This is `CreateInstance`, second half** — it picks up exactly where the
section 1 listing stopped, with `instanceExtensions` and `layers` already
populated.

There is a bootstrapping problem: the debug messenger is created *from* an
instance, so it cannot report errors in creating that instance. The fix is that
`VkDebugUtilsMessengerCreateInfoEXT` may be chained into
`VkInstanceCreateInfo::pNext`, where the layer picks it up and uses it for the
duration of `vkCreateInstance` and `vkDestroyInstance`.

This is your first real `pNext` chain, and the pattern is worth internalizing
now because device creation uses a longer one:

```cpp
// makeMessengerInfo and debugCallback are both defined in section 3. They are
// file-scope, above the namespace block, so they are already in scope here.
// Section 3 uses the same helper, which is why it is a helper and not a
// struct literal typed out twice.
VkDebugUtilsMessengerCreateInfoEXT messengerInfo = makeMessengerInfo();

// Opt in to the check that is off by default: synchronization validation.
// VK_EXT_layer_settings is the current way to configure the layer from code.
// "enables" is the older setting name - see the note after this block.
const char* const enables[] = { "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT" };
// And make it follow what shaders read and write through descriptors, which
// it ignores by default - see "One blind spot" after this block.
const VkBool32 trackShaderAccesses = VK_TRUE;
const VkLayerSettingEXT validationSettings[] = {
    { .pLayerName   = "VK_LAYER_KHRONOS_validation",
      .pSettingName = "enables",
      .type         = VK_LAYER_SETTING_TYPE_STRING_EXT,
      .valueCount   = 1,
      .pValues      = enables },
    { .pLayerName   = "VK_LAYER_KHRONOS_validation",
      .pSettingName = "syncval_shader_accesses_heuristic",
      .type         = VK_LAYER_SETTING_TYPE_BOOL32_EXT,
      .valueCount   = 1,
      .pValues      = &trackShaderAccesses },
};

VkLayerSettingsCreateInfoEXT layerSettings{
    .sType        = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT,
    .pNext        = &messengerInfo,
    .settingCount = 2,
    .pSettings    = validationSettings,
};

// m_validationEnabled, not enableValidation: without the layer, neither
// extension above was enabled, and chaining their structs is invalid.
const VkInstanceCreateInfo instanceInfo{
    .sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    .pNext                   = m_validationEnabled ? &layerSettings : nullptr,
    .pApplicationInfo        = &applicationInfo,
    .enabledLayerCount       = static_cast<uint32_t>(layers.size()),
    .ppEnabledLayerNames     = layers.data(),
    .enabledExtensionCount   = static_cast<uint32_t>(instanceExtensions.size()),
    .ppEnabledExtensionNames = instanceExtensions.data(),
};

VkInstance instance = VK_NULL_HANDLE;
const VkResult result = vkCreateInstance(&instanceInfo, nullptr, &instance);
if (result != VK_SUCCESS)
{
    return InitializationResult::failure(
        std::format("vkCreateInstance failed: {}", string_VkResult(result)));
}
m_instance = instance;

return InitializationResult::success();
```

That is `CreateInstance` complete. `string_VkResult` comes from
`<vulkan/vk_enum_string_helper.h>` in the SDK, and it is worth the include the
first time you read `VK_ERROR_INCOMPATIBLE_DRIVER` instead of `-9`.

**What the two settings do.** The first turns on *synchronization
validation*, which watches the order in which commands read and write memory
and reports a missing barrier — Chapter 4's subject — even when the mistake
happens to work on your GPU. It costs a little speed and catches exactly the
bugs that corrupt on someone else's machine, so it is on from the start.

**One blind spot.** The second setting, `syncval_shader_accesses_heuristic`, makes
it also follow what shaders read and write through descriptors (Chapter 8), which
by default it does not; it is called a heuristic because it can, rarely, report a
hazard that is not one, and Chapter 20, section 5 shows what it still cannot see.

**Expect one warning on every Debug start**, `VALIDATION-SETTINGS`, saying
that `"enables"` is deprecated. It is deliberate. The replacement setting,
`"validate_sync"`, is one a `vkconfig` override (Chapter 1, section 5) can also
set, and an override's value outranks the program's; `"enables"` is a separate
setting the override leaves alone, so sync validation stays on even under an
override that sets `validate_sync = false`.

Chapter 5's exit check proves the layer live: one deliberately wrong barrier
that must produce a `SYNC-HAZARD` error, and until it has fired a quiet run
proves nothing. If it stays silent, see Chapter 1, section 5, or set
`VK_LAYER_VALIDATE_SYNC=1` for one run to force it on.

The `pNext` rules, since they are easy to get subtly wrong:

- Each struct in the chain sets its own `sType`. Whoever reads the chain — the
  loader, a layer, the driver — finds its own struct by reading `sType` from
  each node.
- Order does not matter.
- The chain must outlive the create call. Every struct above is a stack local
  in the same scope as `vkCreateInstance` — that is deliberate. A `pNext`
  pointing at a destroyed temporary is a classic and very confusing crash.
- Chaining a struct whose extension you did not enable is invalid. Validation
  reports it; without validation, the best case is that the driver ignores it.

---

## 3. The debug callback

Two pieces here, and they live in different places. The callback itself is a
free function at file scope: Vulkan calls it through a plain function pointer,
which rules out a non-static member, and it needs nothing from the class. (A
static member would also work; section 4's `GlfwWindow` uses those for its GLFW
callbacks.) Creating the messenger is `CreateMessenger`, which runs after
`CreateInstance` succeeds.

`PF_DEBUG_BREAK` does not exist yet — write it first. It is one macro, and it
is what lets the callback below stop the debugger on the offending call:

```cpp
// Source/PillowFort/ErrorReporting/DebugBreak.h
#pragma once

#ifdef PF_DEBUG
    #include <windows.h>   // IsDebuggerPresent; premake defines WIN32_LEAN_AND_MEAN and NOMINMAX
    // Break only when a debugger is there to catch it. Without one, __debugbreak
    // ends the process on the spot (exit code 0x80000003) - which turns a logged
    // validation error in a command-line run into what looks like a crash.
    #define PF_DEBUG_BREAK() do { if (IsDebuggerPresent()) { __debugbreak(); } } while (0)
#else
    #define PF_DEBUG_BREAK() ((void)0)
#endif
```

```cpp
// File scope, above the namespace block.
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT types,
    const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
    void* /*userData*/)
{
    // The message ID (a VUID, or a name like SYNC-HAZARD-WRITE-AFTER-WRITE) is what
    // you search for, and recent layers no longer repeat it inside pMessage. The
    // spec allows it to be null.
    const char* const messageId =
        callbackData->pMessageIdName != nullptr ? callbackData->pMessageIdName : "no ID";
    const std::string text = std::format("Vulkan [{}]: {}", messageId, callbackData->pMessage);

    const bool isError = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) != 0;
    if (isError)
    {
        Log::error(text.c_str());
    }
    else
    {
        Log::warning(text.c_str());
    }

    // Break on errors the validation layer found in *our* calls. The loader and
    // other installed layers (overlays, capture tools) report through this same
    // callback as GENERAL messages; their complaints are not bugs in this code.
    if (isError && (types & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) != 0)
    {
        // Break here so the debugger stops on the offending call, not several
        // frames later.
        PF_DEBUG_BREAK();
    }

    // VK_FALSE means "do not abort the call that triggered this".
    // VK_TRUE is reserved for layer development and will break your app.
    return VK_FALSE;
}
```

**Break on validation errors in Debug.** This is the single highest-value habit
in this whole tutorial. The stack at the break points directly at the offending
`vkCmd*` call. Without it you get a message with no context and have to bisect.

Both section 2 and `CreateMessenger` need the same create-info, so it is a
helper rather than a struct literal written out twice. Section 2's `pNext`
chain covers instance creation and teardown; the messenger covers everything
in between.

```cpp
// File scope, above the namespace block. Section 2 calls this too.
static VkDebugUtilsMessengerCreateInfoEXT makeMessengerInfo()
{
    return {
        .sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT
                         | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
                         | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
                         | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = &debugCallback,
        .pUserData       = nullptr,
    };
}
```

**This is `CreateMessenger`.** `VK_EXT_debug_utils` is an extension, and
`vulkan-1.dll` does not export its functions; they must be looked up with
`vkGetInstanceProcAddr`, or the build fails with `LNK2019`. The window-system
extensions are the exception: the loader exports those, which is why section 8
calls `vkDestroySurfaceKHR` directly and Chapter 3 calls
`vkCreateSwapchainKHR` the same way.

```cpp
InitializationResult VulkanInstance::CreateMessenger()
{
    const VkDebugUtilsMessengerCreateInfoEXT messengerInfo = makeMessengerInfo();

    auto createMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));

    // Initialize only calls this when m_validationEnabled is true, which means
    // VK_EXT_debug_utils was enabled, so this should never be null. If it is,
    // losing messages is not worth refusing to start over.
    if (createMessenger == nullptr)
    {
        Log::warning("vkCreateDebugUtilsMessengerEXT not found. Continuing without a messenger.");
        return InitializationResult::success();
    }

    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    const VkResult result =
        createMessenger(m_instance, &messengerInfo, nullptr, &messenger);
    if (result != VK_SUCCESS)
    {
        return InitializationResult::failure(
            std::format("vkCreateDebugUtilsMessengerEXT failed: {}",
                        string_VkResult(result)));
    }
    m_messenger = messenger;
    return InitializationResult::success();
}
```

(Chapter 33, section 6 loads five more extension functions by name, for
acceleration structures. They belong to the device rather than the instance,
so it looks them up with `vkGetDeviceProcAddr` instead.)

When the first message arrives,
[Chapter 34, section 5](34-Debugging.md#5-reading-validation-messages) shows
how to read it.

---

## 4. The window, and the surface

Section 5 has to ask whether a queue can present to the window, and Vulkan
only answers that about a `VkSurfaceKHR`: the window, wrapped. So this section
writes the window first, then wraps it.

### The window module (ROADMAP step 2)

ROADMAP step 2, the window and the frame loop, has no chapter of its own. The
window is written here, and the real loop in Chapter 5. It is a module of its own,
`Window`, in `Source/PillowFort/Window/` and `namespace pf::window`, and it knows
nothing about Vulkan. Its functions are lowercase (`initialize`, `shutdown`), like
those of the classes in Chapters 3–8; `VulkanInstance` uses the PascalCase that
newer code follows. Both spellings are in the book, and neither is a mistake.

**Set up the class: `GlfwWindow`.** Write all of it, the `.cpp` too. It is short, and it
runs before there is any Vulkan. One run of the program:

- `main` opens a window with a width, a height and a title. GLFW may fail to start,
  and the window may fail to open.
- `CreateSurface`, below, and Chapter 3's swapchain borrow the raw `GLFWwindow*`.
- Every frame the loop asks whether the window should close, and whether it is
  minimized. It lets GLFW handle what has happened, and then wants the list of
  everything that happened since the last frame. While the window is minimized, it
  sleeps until something happens.
- At the end the window is destroyed, and GLFW is shut down.

GLFW does not hand out such a list. It calls C functions that you registered, in the
middle of `glfwPollEvents`, and tells them what happened and to which `GLFWwindow*`. Of
your object it knows nothing. So decide:

1. What does one entry of the list look like? Five kinds are coming: the framebuffer
   was resized (now), a key, a mouse button, the scroll wheel and the cursor
   (Chapter 7). What does each of them have to carry?
2. How does a C function find your object? With every window GLFW keeps one `void*`
   for you: `glfwSetWindowUserPointer` stores it, and `glfwGetWindowUserPointer` gives
   it back.
3. What follows from that for copying or moving the object?

The calls you need: `glfwInit`, `glfwWindowHint` (with `GLFW_CLIENT_API` and
`GLFW_NO_API`, or GLFW creates an OpenGL context, which conflicts with Vulkan),
`glfwCreateWindow`, `glfwSetFramebufferSizeCallback`, `glfwGetFramebufferSize`,
`glfwWindowShouldClose`, `glfwPollEvents`, `glfwWaitEvents`, `glfwDestroyWindow` and
`glfwTerminate`.

All of it goes into `GlfwWindow.h` and `GlfwWindow.cpp`. This header may include
`<GLFW/glfw3.h>`: Chapter 7 needs its callback types there.

<details>
<summary>The names later chapters use, for when you have decided</summary>

- `WindowConfig`, with `width`, `height` and `title`, in this order;
- `EventKind`: `FramebufferResized`, `Key`, `MouseButton`, `Scroll`,
  `CursorPosition`;
- `Event`, with `kind`, `code`, `action`, `mods`, `x` and `y` (both `double`), the
  questions `isKeyboard()` and `isMouse()`, and five small static functions that make
  one: `framebufferResized()`, `key(code, action, mods)`,
  `mouseButton(button, action, mods)`, `scroll(x, y)` and `cursorPosition(x, y)`;
- `GlfwWindow`, with `initialize`, `shutdown`, `handle`, `shouldClose`,
  `isMinimized`, `pollEvents`, `waitEvents` and `drainEvents`, the member `m_window`, and
  two private helpers for its callbacks: `self(window)`, which returns a pointer to your
  object, and `queueEvent(event)`.

</details>

<details>
<summary>One way to set it up: <code>GlfwWindow.h</code></summary>

```cpp
// Source/PillowFort/Window/GlfwWindow.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"

#include <GLFW/glfw3.h>   // callback typedefs; Chapter 07's InputForwarding uses them
#include <vector>

namespace pf::window {

struct WindowConfig
{
    int         width  = 1280;
    int         height = 720;
    const char* title  = "PillowFort";
};

enum class EventKind { FramebufferResized, Key, MouseButton, Scroll, CursorPosition };

// One queued event. The GLFW callbacks push these; the frame loop drains them
// once per frame (ROADMAP step 2).
struct Event
{
    EventKind kind   = EventKind::FramebufferResized;
    int       code   = 0;     // key or mouse button
    int       action = 0;     // GLFW_PRESS, GLFW_RELEASE, GLFW_REPEAT
    int       mods   = 0;
    double    x      = 0.0;   // scroll offset or cursor position
    double    y      = 0.0;

    static Event framebufferResized()                  { return { EventKind::FramebufferResized }; }
    static Event key(int keyCode, int act, int mod)    { return { EventKind::Key, keyCode, act, mod }; }
    static Event mouseButton(int button, int act, int mod) { return { EventKind::MouseButton, button, act, mod }; }
    static Event scroll(double dx, double dy)          { return { EventKind::Scroll, 0, 0, 0, dx, dy }; }
    static Event cursorPosition(double px, double py)  { return { EventKind::CursorPosition, 0, 0, 0, px, py }; }

    bool isKeyboard() const { return kind == EventKind::Key; }
    bool isMouse() const
    {
        return kind == EventKind::MouseButton || kind == EventKind::Scroll ||
               kind == EventKind::CursorPosition;
    }
};

// Chapter 07 section 4 declares InputForwarding here, above the class.

class GlfwWindow
{
public:
    GlfwWindow() = default;
    GlfwWindow(const GlfwWindow&) = delete;
    GlfwWindow& operator=(const GlfwWindow&) = delete;

    InitializationResult initialize(const WindowConfig& config);
    void shutdown();

    GLFWwindow* handle() const      { return m_window; }
    bool        shouldClose() const { return glfwWindowShouldClose(m_window) == GLFW_TRUE; }
    bool        isMinimized() const;   // framebuffer size is zero
    void        pollEvents()        { glfwPollEvents(); }
    void        waitEvents()        { glfwWaitEvents(); }

    // Everything queued since the last call. Call once per frame.
    std::vector<Event> drainEvents();

    // Chapter 07 adds: void setInputForwarding(const InputForwarding& forwarding);

private:
    static GlfwWindow* self(GLFWwindow* window)
    {
        return static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
    }
    void queueEvent(const Event& event) { m_events.push_back(event); }

    static void onFramebufferResized(GLFWwindow* window, int width, int height);
    // Chapter 07 adds onKey, onChar, onMouseButton, onScroll, onCursorPos,
    // onCursorEnter, and onWindowFocus.

    GLFWwindow*        m_window = nullptr;
    std::vector<Event> m_events;
    // Chapter 07 adds: InputForwarding m_forwarding;
};

} // namespace pf::window
```

- **One struct for every kind of event.** `kind` says which of the other fields
  count, and the five small functions fill in the right ones, so that no callback has
  to remember the order. A resize carries nothing. Whoever reacts to it asks for the
  size at that moment, because the window may have changed again since.
- **The `void*` is the object's address.** `self` turns it back into the object.
- **So the object must not move.** GLFW keeps the address until the window is
  destroyed. Copying is deleted, which rules out an implicit move too.

</details>

<details>
<summary>And its <code>GlfwWindow.cpp</code></summary>

```cpp
// Source/PillowFort/Window/GlfwWindow.cpp, inside namespace pf::window
InitializationResult GlfwWindow::initialize(const WindowConfig& config)
{
    if (glfwInit() != GLFW_TRUE)
    {
        return InitializationResult::failure("glfwInit failed. No display?");
    }

    // Without this GLFW creates an OpenGL context, which conflicts with Vulkan.
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    m_window = glfwCreateWindow(config.width, config.height, config.title, nullptr, nullptr);
    if (m_window == nullptr)
    {
        return InitializationResult::failure("glfwCreateWindow failed.");
    }

    // The resize event Chapter 03 reacts to. GLFW hands back the void* stored here.
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, &GlfwWindow::onFramebufferResized);
    // Chapter 07 registers its input callbacks here the same way.
    return InitializationResult::success();
}

void GlfwWindow::shutdown()
{
    // After VulkanRenderer::shutdown: the surface must already be gone.
    if (m_window != nullptr)
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();
}

bool GlfwWindow::isMinimized() const
{
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);
    return width == 0 || height == 0;
}

std::vector<Event> GlfwWindow::drainEvents()
{
    std::vector<Event> events;
    events.swap(m_events);   // hands back everything queued and leaves the queue empty
    return events;
}

void GlfwWindow::onFramebufferResized(GLFWwindow* window, int /*width*/, int /*height*/)
{
    self(window)->queueEvent(Event::framebufferResized());
}
```

(`glfwGetError` knows why a call failed. A message that asks it is better than these
two.)

</details>

**Run it.** In `Source/SandboxGame/Main.cpp`, put this in place of what `main` does so
far: open a window and, until it should close, sleep while it is minimized; otherwise
poll, and log one line (`Log::info`) for every resize in the list. At the end shut the
window down, also if it never opened. Regenerate, build, and start the program. An
empty window opens, and the console stays quiet. Now drag an edge of the window for a
few seconds. When do the lines come, and how many?

<details>
<summary>Check your answer, and one <code>main</code> to try it with</summary>

```cpp
// Source/SandboxGame/Main.cpp, for now. Chapter 5 writes the real loop.
#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/Window/GlfwWindow.h"

using namespace pf;

int main()
{
    window::GlfwWindow window;
    if (const auto result = window.initialize({ 1280, 720, "PillowFort" }); !result)
    {
        Log::error(result.message());
        window.shutdown();   // GLFW may have started, even if the window did not open
        return 1;
    }

    while (!window.shouldClose())
    {
        if (window.isMinimized()) { window.waitEvents(); continue; }
        window.pollEvents();
        for (const window::Event& event : window.drainEvents())
        {
            if (event.kind == window::EventKind::FramebufferResized) { Log::info("framebuffer resized"); }
        }
    }

    window.shutdown();
    return 0;
}
```

None while you drag, then many at once when you let go. While the user drags a
window's edge, Windows runs a message loop of its own, and `glfwPollEvents` does not
return until they let go. Your callback is called all the while and fills the list;
your loop gets to read it only afterwards.

(Nothing in this loop waits for the display yet, so it keeps one CPU core busy.)

</details>

One ordering rule is easy to get wrong, and its failure is confusing:
`glfwInit()` must run before `vkCreateInstance`, because
`glfwGetRequiredInstanceExtensions` returns `nullptr` until it has, and
`CreateInstance` then reports that no installed driver supports presentation,
which sends you looking at the driver instead of at the call order.

**The drag you just tried matters again**, at the end of Chapter 3 and in Chapter 5.
Your frame loop is frozen for the whole of it, so the swapchain is recreated once, on
release, and the window shows stale contents meanwhile. That is acceptable, and it is
what this tutorial assumes. If you want live resizing, the standard fix is to also draw
a frame from `glfwSetWindowRefreshCallback`, which GLFW keeps calling during the drag,
at the price of rendering from inside a callback.

### The surface

**This is `CreateSurface`.** It runs third, after the instance and messenger
exist, and before device selection — because "can this queue family present to
this surface" is a question about a specific surface, and section 5 has to ask
it.

```cpp
InitializationResult VulkanInstance::CreateSurface(GLFWwindow* window)
{
    // The Window module owns the GLFWwindow*; VulkanGraphics borrows it.
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    const VkResult result = glfwCreateWindowSurface(m_instance, window, nullptr, &surface);
    if (result != VK_SUCCESS)
    {
        return InitializationResult::failure(
            std::format("glfwCreateWindowSurface failed: {}", string_VkResult(result)));
    }
    m_surface = surface;
    return InitializationResult::success();
}
```

At shutdown, `vkDestroySurfaceKHR` must run **before** `glfwDestroyWindow`.
ROADMAP already calls this out; it is worth restating because the crash it
produces looks like a driver bug.

**Run it a second time.** The first three steps of `Initialize` can work now. Turn its
calls of `SelectPhysicalDevice` and `CreateDevice` into comments, until sections 5 and 6
have written them. Write a short `Shutdown`, too. It destroys the surface, the messenger
and the instance, in this order, and each only if it exists.
(`vkDestroyDebugUtilsMessengerEXT` has to be looked up, like its create function.) Then
let `main` start a `VulkanInstance` after the window, and shut it down before the window.
The fold in the exit check shows the lines.

Regenerate, build in Debug, and start it. The compiler warns that `preferredGpu` is not
used yet. The program prints section 2's warning, `VALIDATION-SETTINGS`: the validation
layer is there, and your callback works. (A `Loader Message` about another program's
overlay may come before it. Ignore that one.) When you close the window, it says nothing
more.

---

## 5. Choosing a physical device

**This is `SelectPhysicalDevice`.** It picks `m_physicalDevice` and records
`m_graphicsFamily`; it creates nothing, so there is nothing to destroy later.

This is where most hand-written Vulkan gets sloppy — "pick the first discrete
GPU" works on your machine and fails on a laptop with a disabled dGPU. Check
actual requirements instead, and only then express a preference.

For each `VkPhysicalDevice`, ask these questions, **in this order**:

1. Does it support Vulkan 1.3? (`VkPhysicalDeviceProperties::apiVersion`)
2. Does it support `VK_KHR_swapchain`?
3. Does it support `dynamicRendering` and `synchronization2`?
4. Does it have a queue family with graphics + compute + presentation to our
   surface?
5. Does the surface report at least one format and one present mode on it?

The order is not cosmetic. Question 3 chains `VkPhysicalDeviceVulkan13Features`
into a query, and doing that on a 1.2 device is itself invalid — so question 1
has to reject those devices first. Question 5 is the one Chapter 3 leans on:
its `chooseSurfaceFormat` falls back to `formats[0]` on the strength of it.

Questions 2 and 3 ask about two different things. An *extension*, like
`VK_KHR_swapchain`, adds functions and types. A *feature*, like
`dynamicRendering`, switches on an optional capability of something that
already exists. A device must support both, and both are then requested when
it is created (section 6): the extension by its name string, the feature by
setting its field to `VK_TRUE`.

Question 2 is the enumerate-twice pattern from section 1 again, over device
extensions this time:

```cpp
// File scope, above the namespace block.
static bool hasDeviceExtension(VkPhysicalDevice device, const char* name)
{
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());

    for (const VkExtensionProperties& extension : available)
    {
        if (std::strcmp(extension.extensionName, name) == 0) { return true; }
    }
    return false;
}
```

Question 3 introduces the pattern you will use constantly:

```cpp
// File scope, above the namespace block.
static bool hasRequiredFeatures(VkPhysicalDevice device)
{
    VkPhysicalDeviceVulkan13Features features13{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
    };
    VkPhysicalDeviceVulkan12Features features12{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &features13,
    };
    VkPhysicalDeviceFeatures2 features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &features12,
    };

    vkGetPhysicalDeviceFeatures2(device, &features);

    return features13.dynamicRendering == VK_TRUE
        && features13.synchronization2 == VK_TRUE;
}
```

You build the chain, hand it to `vkGetPhysicalDeviceFeatures2`, and the driver
fills in every struct in it. The same chain shape, with values you *set*
instead of read, is what you pass to `vkCreateDevice`. Nothing reads
`features12` yet: it is in the chain so that a 1.2 feature such as section 7's
`scalarBlockLayout` is one field away when you want it.

**Query and enable are two separate chains.** A tempting shortcut is to pass
the queried struct straight into `vkCreateDevice`, which enables every feature
the device supports. Do not. Enabling `robustBufferAccess` you never asked for
costs performance, and a feature that is on by accident is one your code can
come to rely on without ever checking for it — until it runs on a GPU that
lacks it. Verify what you need, then enable exactly that.

### Queue families

A queue family is a group of identical queues with a capability mask. On
desktop GPUs you typically see a universal family (graphics + compute +
transfer), often a compute + transfer family for async compute, and a
transfer-only family for the DMA engine. ROADMAP uses one graphics +
presentation queue, which is right for this engine: with one queue there are no
ownership transfers between families and no semaphores between queues, so
Chapter 4's barriers never cross from one queue to another. Two notes for
later:

- The spec guarantees that any family with `VK_QUEUE_GRAPHICS_BIT` or
  `VK_QUEUE_COMPUTE_BIT` also supports transfer, so a single universal queue
  handles staging uploads too. `VK_QUEUE_TRANSFER_BIT` may not be listed in the
  flags even though it is supported.
- Presentation support is not a queue flag. It is a per-family, per-surface
  question: `vkGetPhysicalDeviceSurfaceSupportKHR(device, familyIndex, surface, &supported)`.

<a id="ch02-queue-family"></a>

#### Attempt CH02-queue-family: choose one queue that can do the work

Write the file-scope helper
`QueueFamilySelection selectQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface)`
before you open the worked solution below. The result has a
`graphicsAndPresent` family index and an `isComplete()` test; represent an
unselected index explicitly.
Return the first family that supports graphics, compute and presentation to
this surface, or an incomplete selection when none does. Reason through a
device with graphics on family 0 but presentation only on family 1: this
one-queue design must reject it. A family with graphics and presentation but
no compute must also be rejected. The selected family has to create the queue at the
end of this chapter, and present from Chapter 5 on, without validation errors.

**Acceptance:** Select the first graphics/compute/present family; split presentation or missing compute yields an incomplete selection, and the chosen queue presents successfully in Chapter 5.

**Transfer:** The helper asks the driver directly, so do this one on paper: trace its loop for a device whose only suitable family is index 2, with family 0 lacking presentation and family 1 lacking compute. Predict the selected index and check that nothing in the helper assumes family 0.

<details>
<summary>Hint 1: a queue's capabilities and presentation are different questions</summary>

Graphics and compute are bits in the family's capability mask. Presentation
depends on this surface, so it requires a separate query for each candidate.
Do not assume that family 0 is suitable because it works on your computer.

</details>

<details>
<summary>Hint 2: keep the incomplete result representable</summary>

Use a selection struct whose index initially means "not selected" and whose
`isComplete()` tests that sentinel. Enumerate all family properties, then
walk them until one satisfies all three requirements.

</details>

<details>
<summary>Hint 3: make each test explicit</summary>

Use `VK_QUEUE_FAMILY_IGNORED` for the initial index, test
`VK_QUEUE_GRAPHICS_BIT` and `VK_QUEUE_COMPUTE_BIT`, and initialize a
`VkBool32` to `VK_FALSE` before the surface-support query. Store the index
only when all three tests pass.

</details>

<details>
<summary>Worked solution: queue-family selection</summary>

```cpp
// File scope, above the namespace block - both of these.
struct QueueFamilySelection
{
    uint32_t graphicsAndPresent = VK_QUEUE_FAMILY_IGNORED;
    bool isComplete() const { return graphicsAndPresent != VK_QUEUE_FAMILY_IGNORED; }
};

static QueueFamilySelection selectQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

    QueueFamilySelection selection;
    for (uint32_t index = 0; index < count; ++index)
    {
        const bool supportsGraphics = (families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        const bool supportsCompute  = (families[index].queueFlags & VK_QUEUE_COMPUTE_BIT) != 0;

        VkBool32 supportsPresent = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, index, surface, &supportsPresent);

        if (supportsGraphics && supportsCompute && supportsPresent == VK_TRUE)
        {
            selection.graphicsAndPresent = index;
            break;
        }
    }
    return selection;
}
```

The complete device-selection implementation is
the reference's `Source/PillowFort/VulkanGraphics/VulkanInstance.cpp`.

</details>

#### Why require compute now

Requiring compute on the same family now — before you need it — means the compute
chapters (20 onward) need no device-selection changes. It costs almost
nothing, unlike section 7's speculative features: the spec requires an
implementation that offers graphics to expose at least one queue family with
graphics and compute together. A universal desktop family commonly satisfies all three, but its
index is discovered rather than assumed. Rejecting devices that need split
queues is this tutorial's explicit one-queue scope, not a claim that Vulkan
cannot use them.

### Putting the questions together

One helper asks all five and says which one failed. Returning the reason rather
than a `bool` is what turns "no suitable GPU" into a message you can act on:

```cpp
// File scope, above the namespace block. nullptr means the device is usable.
static const char* rejectionReason(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(device, &properties);

    if (properties.apiVersion < VK_API_VERSION_1_3)                   { return "no Vulkan 1.3"; }
    if (!hasDeviceExtension(device, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) { return "no VK_KHR_swapchain"; }
    if (!hasRequiredFeatures(device))                                 { return "no dynamicRendering or synchronization2"; }
    if (!selectQueueFamilies(device, surface).isComplete())           { return "no graphics + compute + present queue family"; }

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);
    if (formatCount == 0 || presentModeCount == 0)                    { return "surface reports no formats or present modes"; }

    return nullptr;
}
```

`SelectPhysicalDevice` is then a loop over the devices. It skips the unusable
ones with a note of why, and **lets you choose among the rest**: a laptop with
an integrated and a discrete GPU has two good answers, and which one is better
depends on what you are testing — so the choice is a setting, not a guess
buried in code. Without a setting it prefers a discrete GPU. It logs every
usable device either way, which is what tells you what to ask for.

```cpp
InitializationResult VulkanInstance::SelectPhysicalDevice(std::string_view preferredGpu)
{
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(m_instance, &count, nullptr);
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(m_instance, &count, devices.data());

    std::string rejected;   // every device passed over, and why
    std::string usable;     // every device that would work, for the log

    VkPhysicalDevice requested           = VK_NULL_HANDLE;   // matched preferredGpu
    VkPhysicalDevice automatic           = VK_NULL_HANDLE;   // first usable, discrete wins
    bool             automaticIsDiscrete = false;

    for (VkPhysicalDevice device : devices)
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        const std::string_view name = properties.deviceName;

        if (const char* reason = rejectionReason(device, m_surface))
        {
            rejected += std::format("\n  {}: {}", name, reason);
            continue;
        }
        usable += std::format("\n  {}", name);

        // An explicit request wins: the first usable device whose name contains
        // it. Case-sensitive, so "RTX", not "rtx".
        if (!preferredGpu.empty() && requested == VK_NULL_HANDLE &&
            name.find(preferredGpu) != std::string_view::npos)
        {
            requested = device;
        }

        const bool isDiscrete = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
        if (automatic == VK_NULL_HANDLE || (isDiscrete && !automaticIsDiscrete))
        {
            automatic           = device;
            automaticIsDiscrete = isDiscrete;
        }
    }

    if (automatic == VK_NULL_HANDLE)
    {
        return InitializationResult::failure(
            std::format("No GPU meets the requirements ({} found).{}", count, rejected));
    }

    Log::info(std::format("Usable GPUs:{}", usable).c_str());
    if (!rejected.empty())
    {
        Log::info(std::format("Rejected GPUs:{}", rejected).c_str());
    }

    // A request that matches nothing is a typo or a missing driver, not a
    // reason to refuse to start. Say so, and carry on with the automatic pick.
    if (!preferredGpu.empty() && requested == VK_NULL_HANDLE)
    {
        Log::warning(std::format("No usable GPU name contains \"{}\"; choosing automatically.",
                                 preferredGpu).c_str());
    }

    m_physicalDevice = (requested != VK_NULL_HANDLE) ? requested : automatic;
    m_graphicsFamily = selectQueueFamilies(m_physicalDevice, m_surface).graphicsAndPresent;

    VkPhysicalDeviceProperties chosen{};
    vkGetPhysicalDeviceProperties(m_physicalDevice, &chosen);
    // driverVersion's encoding is vendor-specific, so print it raw rather than
    // pretend VK_API_VERSION_MAJOR applies to it.
    Log::info(std::format("GPU: {} (driver {:#x})", chosen.deviceName, chosen.driverVersion).c_str());

    return InitializationResult::success();
}
```

---

## 6. Creating the logical device

**This is `CreateDevice`, the last step.** It uses the `m_physicalDevice` and
`m_graphicsFamily` that section 5 chose, and fills in `m_device` and
`m_graphicsQueue`. It asks for exactly what section 5 verified and nothing
more: one queue from that family, the one device extension, and the two 1.3
features. `queuePriority` is a hint between 0 and 1 for how the driver
schedules this device's queues against each other; with a single queue it
changes nothing, and 1.0 is the usual value.

```cpp
InitializationResult VulkanInstance::CreateDevice()
{
    const float queuePriority = 1.0f;

    const VkDeviceQueueCreateInfo queueInfo{
        .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = m_graphicsFamily,
        .queueCount       = 1,
        .pQueuePriorities = &queuePriority,
    };

    const char* deviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VkPhysicalDeviceVulkan13Features enable13{
        .sType            = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .synchronization2 = VK_TRUE,
        .dynamicRendering = VK_TRUE,
    };

    VkPhysicalDeviceFeatures2 enabledFeatures{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &enable13,
    };

    const VkDeviceCreateInfo deviceInfo{
        .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext                   = &enabledFeatures,
        .queueCreateInfoCount    = 1,
        .pQueueCreateInfos       = &queueInfo,
        .enabledExtensionCount   = 1,
        .ppEnabledExtensionNames = deviceExtensions,
        .pEnabledFeatures        = nullptr,   // must be null when using pNext features2
    };

    VkDevice device = VK_NULL_HANDLE;
    const VkResult result = vkCreateDevice(m_physicalDevice, &deviceInfo, nullptr, &device);
    if (result != VK_SUCCESS)
    {
        return InitializationResult::failure(
            std::format("vkCreateDevice failed: {}", string_VkResult(result)));
    }
    m_device = device;

    vkGetDeviceQueue(m_device, m_graphicsFamily, 0, &m_graphicsQueue);
    return InitializationResult::success();
}
```

The one rule people trip over: **`pEnabledFeatures` must be `nullptr` if you
chain `VkPhysicalDeviceFeatures2` into `pNext`.** Setting both is a validation
error. `VkPhysicalDeviceFeatures2::features` is where the old 1.0 feature bits
live now.

Note that queues are *retrieved*, not created, and are destroyed with the
device. There is no `vkDestroyQueue`.

---

## 7. What to enable later, and why not now

You will come back to this function several times: each later chapter that
needs a feature adds it to `CreateDevice`'s chain itself, and says so —
`samplerAnisotropy` and `shaderDemoteToHelperInvocation` in Chapter 15, the two
indirect-draw features in Chapter 19, buffer device addresses in Chapter 33. If
the spec makes the feature optional and the chapter cannot run without it, it
adds a check to `hasRequiredFeatures` as well, so a GPU without it is rejected
with a reason (section 5). A feature only one demo needs is a third case:
Chapter 33 enables ray queries only on a GPU that has them, and its demo checks
a flag, so the rest of the program still starts without them. Two features are
named later but never enabled by the reference, `scalarBlockLayout` (a
`VkPhysicalDeviceVulkan12Features` field; Chapter 8, section 8) and
`subgroupSizeControl` with `computeFullSubgroups`
(`VkPhysicalDeviceVulkan13Features` fields; Chapter 20, section 8, for the
faster FFT that
[Chapter 29's Where to go from here](FFTOceanSurface.md#where-to-go-from-here)
sketches). If you want them, they go in the same way.

Deliberately **not** enabling any of them now is the point. Every enabled
feature is a hardware requirement — `vkCreateDevice` fails with
`VK_ERROR_FEATURE_NOT_PRESENT` on a GPU without it — and a program that will
not start at all because you speculatively enabled ray tracing while writing a
triangle is a bad afternoon.

---

## 8. Destruction order

**This is `Shutdown`**, whole, in place of section 4's short one. It runs after a
successful `Initialize` and after a failed one, so every handle may still be null — which is why each destroy is
guarded, and why the handles are reset afterwards so a second call is harmless.

Predict first: the GPU may still be running work the program already submitted.
Where among the destroy calls does `vkDeviceWaitIdle` go, and why there? The
block below is the check.

```cpp
void VulkanInstance::Shutdown()
{
    if (m_device != VK_NULL_HANDLE)
    {
        // First, and never optional. vkDestroyDevice does NOT wait.
        vkDeviceWaitIdle(m_device);
        vkDestroyDevice(m_device, nullptr);
    }
    if (m_surface != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    }
    if (m_messenger != VK_NULL_HANDLE)
    {
        // An extension entry point, so loaded exactly like its create
        // counterpart in section 3.
        auto destroyMessenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (destroyMessenger != nullptr) { destroyMessenger(m_instance, m_messenger, nullptr); }
    }
    if (m_instance != VK_NULL_HANDLE)
    {
        vkDestroyInstance(m_instance, nullptr);
    }

    m_device         = VK_NULL_HANDLE;
    m_graphicsQueue  = VK_NULL_HANDLE;
    m_physicalDevice = VK_NULL_HANDLE;
    m_surface        = VK_NULL_HANDLE;
    m_messenger      = VK_NULL_HANDLE;
    m_instance       = VK_NULL_HANDLE;
}
```

`vkDestroyDevice` does **not** wait for outstanding work, which is why
`vkDeviceWaitIdle` leads. That single line prevents most shutdown validation
errors, and it is the first thing to check when you get "cannot destroy X, it is
in use by command buffer Y". (`vkDeviceWaitIdle` on a null device is itself
invalid, which is the other reason for the guard.)

This is the chapter's initial wait. Chapter 8, section 2 replaces it with
`requireSafeDeviceIdle`: merely calling a wait is not proof that it succeeded.
The complete reference checks completion before destruction and permits only
cleanup, not new work, after device loss.

ROADMAP's stated order — debug panels, then Vulkan objects, then surface, then
window — is correct. Keep it. "Vulkan objects" there means the device and
everything made from it; the instance outlives the surface, because the surface
is destroyed through it, and both go before the window.

---

## Exit check

`Initialize` must make all five calls again. Regenerate, then build Debug and Release with
no errors or warnings. Then let section 4's `main` run the second class as well, if it
does not do so yet: after the window, a
`VulkanInstance`, initialized with the window's handle, `true` for validation, and
`""` for no particular GPU. Shut it down before the window, whether it started or
not. (Chapter 4's `VulkanRenderer` takes it over from `main`.)

<details>
<summary>One way to do it</summary>

`main` includes `PillowFort/VulkanGraphics/VulkanInstance.h`. After
`window.initialize`:

```cpp
    vulkan_graphics::VulkanInstance vulkan;
    if (const auto result = vulkan.Initialize(window.handle(), true, ""); !result)
    {
        Log::error(result.message());
        vulkan.Shutdown();   // destroys whatever Initialize got as far as creating
        window.shutdown();
        return 1;
    }
```

And after the loop:

```cpp
    vulkan.Shutdown();       // before the window's: the surface was made from its handle
    window.shutdown();
```

</details>

Build again, and run it in Debug. One warning about your program is expected, section
2's `VALIDATION-SETTINGS`. The loader may print one before it, a `Loader Message` about
another program's overlay. Ignore that one.

- [ ] Startup prints the selected GPU's name and driver version, after `GPU:`.
- [ ] The callback is proven live: temporarily comment out `vkDestroyDevice`
      in `Shutdown`. When you close the window, Debug should report the leaked
      `VkDevice` at `vkDestroyInstance`, and, if you run under the debugger, stop on
      `PF_DEBUG_BREAK`. `Shutdown` has already destroyed `m_messenger` by
      then, so this report arrives through section 2's `pNext` chain; the
      messenger itself is proven by Chapter 5's sync hazard. (The callback
      only forwards warnings and errors, so silence during a correct run
      proves nothing. If the leak goes unreported, look for startup's "not
      installed" warning: it means the loader found no validation layer, and
      `VK_LAYER_PATH`, if set, overrides where it looks.)
- [ ] Shutdown produces no validation errors.
- [ ] A missing layer is handled both ways it can happen. Change the name passed
      to `isLayerAvailable`: startup warns and runs without validation.
      Change only the name in `layers.push_back`: the loader reports the
      missing layer through the messenger, then startup fails with
      `vkCreateInstance failed: VK_ERROR_LAYER_NOT_PRESENT` — readable, not a
      crash.
- [ ] Make `isInstanceExtensionAvailable` return false only for
      `VK_EXT_layer_settings`. Startup warns and goes on without validation, and
      the instance is still created. Restore the helper afterwards.
- [ ] Temporarily raising the requirement to `VK_MAKE_API_VERSION(0, 1, 99, 0)`
      in `rejectionReason` fails startup with a message that names your GPU and
      gives its rejection reason. (A version no driver reports, so the check
      fails on every machine. The reason still reads "no Vulkan 1.3", because
      that string is fixed — what you are testing is that it reaches the log.)
- [ ] With two GPUs, part of either name as the third argument selects it, and a
      name that matches nothing logs the warning and starts anyway. (From Chapter 5
      on it comes from the command line, as `--gpu`.)

Next: [03 — The Swapchain](03-Swapchain.md)
