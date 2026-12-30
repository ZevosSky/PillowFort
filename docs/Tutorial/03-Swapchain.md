# 03 — The Swapchain

**Goal:** a swapchain that is correct on the first frame and survives resize,
minimize, restore, and monitor changes.

**ROADMAP:** step 4.

**Module:** `VulkanGraphics`, namespace `pf::vulkan_graphics`.

**Prerequisites:** Chapter 2 — the `VulkanInstance` accessors, section 4's
window and surface, and section 5's `rejectionReason`, which guarantees at
least one surface format and present mode. You run this chapter's class at the end
of it, from Chapter 2's `main`, before anything is drawn.

---

## What a swapchain actually is

A ring of images owned by the presentation engine (the compositor, usually
DWM on Windows), plus the rules for borrowing one, drawing into it, and giving
it back. "Ring" describes the reuse, not the order: the engine hands images
back in whatever order suits it, so never assume 0, 1, 2 in turn. You never
allocate its images and you never free them.

The contract per frame is:

1. **Acquire** — ask for the index of an image you may draw into. The call
   returns as soon as the engine knows which image comes next, and may block
   until one is free; but the engine may still be reading that image, so it
   is not safe to write until a semaphore signals.
2. **Render** — record commands targeting that image.
3. **Present** — hand it back, waiting on a semaphore that says rendering
   finished.

The acquire/present pair is why the frame needs binary semaphores (the
swapchain accepts no other kind) and why Chapter 4 has a whole section on
getting them right.

### Set up the class: `VulkanSwapchain`

`VulkanSwapchain` owns the swapchain and everything that is sized from it. **Write its
declaration before you open the one below**, in
`Source/PillowFort/VulkanGraphics/VulkanSwapchain.h`. One run of the program:

- Once Chapter 2's `VulkanInstance` is up, it is handed that object, the raw
  `GLFWwindow*`, and the present mode the user asked for. (Section 3 says what a
  present mode is. The surface has a list of those it offers, and the one asked for may
  not be on it.) It keeps copies of the handles it will need again.
- Every frame, the renderer acquires an image through the raw swapchain handle and
  gets back an index. It draws into that image, through a view of it, and needs the
  size and the format for that.
- When the window changes size, or the user picks another present mode from the
  list, all of it is rebuilt. If the window is minimized at that moment, there is
  nothing to build, and the old swapchain stays.
- At the end it is shut down, before the device and the surface go.

Decide as you write:

1. Which members does it own, and which does it only borrow? One of them is neither:
   it holds the images, and must not destroy them. Why not?
2. What can a rebuild report? Is "worked" or "failed" enough?
3. How many present modes does it have to remember?

Later chapters call `initialize`, `recreate`, `shutdown`, `setPresentMode`, `handle`,
`format`, `extent`, `imageCount`, `image(index)`, `imageView(index)`, `presentMode`
and `supportedPresentModes`. `setPresentMode` takes effect at the next rebuild, and a
rebuild reports a `RecreateResult`. The private steps below are
`createSwapchain(oldSwapchain)`, because Vulkan makes a new swapchain with the old one in
hand, `createImageViews` and `destroyImageViews`.

<details>
<summary>One way to set it up: <code>VulkanSwapchain.h</code></summary>

```cpp
// Source/PillowFort/VulkanGraphics/VulkanSwapchain.h
enum class RecreateResult
{
    Recreated,   // a new swapchain is ready
    Minimized,   // zero-sized window; nothing was touched, try again later
    Failed,      // unrecoverable; the swapchain is gone
};

class VulkanSwapchain
{
public:
    VulkanSwapchain() = default;
    VulkanSwapchain(const VulkanSwapchain&) = delete;
    VulkanSwapchain& operator=(const VulkanSwapchain&) = delete;

    InitializationResult initialize(const VulkanInstance& vulkan, GLFWwindow* window,
                                    VkPresentModeKHR requestedPresentMode);
    RecreateResult recreate();                                  // section 7
    void shutdown();                                            // section 8

    // Chapter 07's picker. Takes effect at the next recreate(); falls back to
    // FIFO if this surface does not offer it (section 3).
    void setPresentMode(VkPresentModeKHR requested) { m_requestedPresentMode = requested; }

    VkSwapchainKHR handle() const                  { return m_swapchain; }
    VkFormat       format() const                  { return m_format; }
    VkExtent2D     extent() const                  { return m_extent; }
    uint32_t       imageCount() const              { return static_cast<uint32_t>(m_images.size()); }
    VkImage        image(uint32_t index) const     { return m_images[index]; }
    VkImageView    imageView(uint32_t index) const { return m_imageViews[index]; }

    VkPresentModeKHR                   presentMode() const           { return m_presentMode; }
    std::span<const VkPresentModeKHR> supportedPresentModes() const { return m_supportedPresentModes; }

private:
    InitializationResult createSwapchain(VkSwapchainKHR oldSwapchain);   // sections 1-6
    InitializationResult createImageViews();                             // section 6
    void destroyImageViews();                                            // section 6

    // Borrowed.
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice         m_device         = VK_NULL_HANDLE;
    VkSurfaceKHR     m_surface        = VK_NULL_HANDLE;
    GLFWwindow*      m_window         = nullptr;

    // Owned, and rebuilt by every recreate().
    VkSwapchainKHR           m_swapchain = VK_NULL_HANDLE;
    VkFormat                 m_format    = VK_FORMAT_UNDEFINED;
    VkExtent2D               m_extent{};
    std::vector<VkImage>     m_images;           // the swapchain's; never destroyed by us
    std::vector<VkImageView> m_imageViews;

    VkPresentModeKHR              m_presentMode          = VK_PRESENT_MODE_FIFO_KHR;   // what we got
    VkPresentModeKHR              m_requestedPresentMode = VK_PRESENT_MODE_FIFO_KHR;   // what was asked for
    std::vector<VkPresentModeKHR> m_supportedPresentModes;   // re-queried by every createSwapchain
};
```

- **The images are the swapchain's.** They come and go with it. The views are
  yours.
- **Three outcomes.** Minimized is not a failure: nothing was touched, and it is
  worth trying again later. A `bool` would have to call it one or the other.
- **Three present modes, or rather two and a list:** what was asked for, what this
  surface gave you, and everything it offers, for Chapter 7's picker.

The header needs `InitializationResult.h`, `<vulkan/vulkan.h>`, `<span>`, `<vector>`,
`struct GLFWwindow;` above the namespace, and a forward declaration of
`class VulkanInstance;` inside it — the `.cpp` includes the real one.

</details>

**Chapter 4 adds one thing more**, a semaphore for each image. You will extend the
class for it then.

`initialize` is the two create steps in order:

```cpp
InitializationResult VulkanSwapchain::initialize(const VulkanInstance& vulkan, GLFWwindow* window,
                                                 VkPresentModeKHR requestedPresentMode)
{
    m_physicalDevice       = vulkan.PhysicalDevice();
    m_device               = vulkan.Device();
    m_surface              = vulkan.Surface();
    m_window               = window;
    m_requestedPresentMode = requestedPresentMode;

    if (auto result = createSwapchain(VK_NULL_HANDLE); !result) { return result; }
    if (auto result = createImageViews(); !result)              { return result; }

    return InitializationResult::success();
}
```

### Where everything lands in the .cpp

The three `choose*` functions in sections 2–4 are the swapchain's whole
configuration layer, and they are **file-scope statics, not members**: each one
decides from data `createSwapchain` has just queried (`chooseExtent` also asks
GLFW for the framebuffer size), and none of them needs the class.

```text
VulkanSwapchain.cpp
  includes (VulkanSwapchain.h, VulkanInstance.h, Log.h, <GLFW/glfw3.h>,
            <vulkan/vk_enum_string_helper.h>, <algorithm>, <format>, <vector>)
  static chooseSurfaceFormat(formats)                     section 2
  static choosePresentMode(modes, requested)              section 3
  static chooseExtent(capabilities, window)               section 4
  namespace pf::vulkan_graphics {
      the members, in section order: initialize (above), createSwapchain (1-6),
      the image views (6), recreate (7), shutdown (8); Chapter 04 adds three more
  }
```

---

## 1. Querying what the surface supports

**This is `createSwapchain`, part 1.** Sections 1 through 6 are one function,
top to bottom. Three queries, all using the enumerate-twice pattern:

```cpp
InitializationResult VulkanSwapchain::createSwapchain(VkSwapchainKHR oldSwapchain)
{
    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, formats.data());

    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount,
                                              presentModes.data());

    const VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(formats);                 // section 2
    const VkPresentModeKHR   presentMode   = choosePresentMode(presentModes,
                                                               m_requestedPresentMode); // section 3
    const VkExtent2D         extent        = chooseExtent(capabilities, m_window);      // section 4

    // >>> Section 5 continues this function here: image count and usage. <<<
}
```

**Re-query capabilities on every recreation.** `currentExtent` is the
surface's size now, so it changes with every resize, and a copy cached at
startup is wrong from the first drag of a window edge. The present-mode list
is re-read for the same reason, and `m_supportedPresentModes` hands the fresh
one to Chapter 7's picker. Because the queries live in
`createSwapchain`, which `recreate()` calls, you get this for free — which is
the reason to put them here rather than in `initialize`.

---

## 2. Choosing the format

### What sRGB is, and the decision it forces

An 8-bit color channel has 256 values. Spread evenly over the amount of light,
too few would land in the darks, where eyes notice small steps, and too many in
the brights, where they do not. So 8-bit images and displays store color on the
**sRGB** curve, roughly `stored = light^(1/2.2)`, which spends more of the 256
values on dark shades:

| Stored byte | As 0-1 | Light it means (linear) |
| --- | --- | --- |
| 0 | 0.0 | 0.0 |
| 64 | 0.25 | 0.05 |
| 128 | 0.5 | 0.22 |
| 188 | 0.74 | 0.5 |
| 255 | 1.0 | 1.0 |

Half the byte values, 0 to 128, cover the darkest fifth of the light.

The trap is arithmetic. Light adds, so anything that mixes light — averaging,
blending, lighting — has to act on the *linear* amounts. Take a pixel on the
edge of a white triangle over black, half covered. Half the light is linear
0.5, which is stored as byte 188. Averaging the stored bytes instead,
`(0 + 255) / 2 = 128`, gives a pixel with 22% of the light, and the edge comes
out visibly too dark. Hence the rule for the whole tutorial: **compute in
linear, and encode to sRGB once, at the end.**

Picking an `_SRGB` format makes the hardware do that encode on every write:
the fragment shader writes linear values and the image stores sRGB bytes.
Chapter 5 comes back to it: a clear color of linear 0.2 is stored as byte 124
and looks mid-grey, not dark. If a surface lacks `B8G8R8A8_SRGB`, the fallback
below can return a UNORM format instead, and then nothing encodes and the
mid-tones come out too dark; section 6's log line names the format you got.

The cost is one gotcha you will hit in Chapter 7: **ImGui's colors are already
sRGB bytes**, so an `_SRGB` attachment encodes them a second time and the panels
look pale. **Start with `_SRGB` now anyway**: the hardware encode is exactly
right for the triangle. Chapter 8 moves the encode into a pass of its own and
changes `preferred` below to `VK_FORMAT_B8G8R8A8_UNORM`, and no other line about
color in this chapter changes. The index's
[Color, across the whole tutorial](../VulkanTutorial.md#color-across-the-whole-tutorial)
lays out the whole plan, chapter by chapter, and why the alternatives lose.

### The preference order, in code

**This is `chooseSurfaceFormat`**, at file scope, above the namespace block.
It asks for `B8G8R8A8_SRGB` in the sRGB color space first, then for any
format the display reads as sRGB, and only then takes the surface's first
format:

```cpp
// File scope, above the namespace block.
static VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats)
{
    // Chapter 08 changes this one constant to VK_FORMAT_B8G8R8A8_UNORM. See above.
    constexpr VkFormat preferred = VK_FORMAT_B8G8R8A8_SRGB;

    for (const VkSurfaceFormatKHR& format : formats)
    {
        if (format.format     == preferred &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            return format;
        }
    }

    // Second choice: any format the display will interpret as sRGB. An HDR
    // surface also lists formats in other color spaces (HDR10, scRGB), and
    // landing on one of those by accident changes what every byte means.
    for (const VkSurfaceFormatKHR& format : formats)
    {
        if (format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { return format; }
    }
    return formats[0];   // non-empty: Chapter 02's rejectionReason checked
}
```

---

## 3. Choosing the present mode

Only `VK_PRESENT_MODE_FIFO_KHR` is guaranteed to exist. It is a true vsync
queue: presents wait for vblank (the moment the display starts a new refresh),
nothing tears (shows the top of one frame and the bottom of the next), and the
queue never drops frames.

| Mode | Behavior | Use it when |
| --- | --- | --- |
| `FIFO` | Queue, waits for vblank. Always available. | Default. Correct for the foundation. |
| `FIFO_RELAXED` | FIFO, but tears if you missed vblank. | You would rather tear than stutter. |
| `MAILBOX` | Queue of one, newest wins, no tearing, no wait. | Interactive tuning. Costs an extra image. |
| `IMMEDIATE` | No sync at all. Tears. | Measuring raw frame time only. |

Everything but FIFO is optional, and support genuinely varies: an integrated
GPU may offer `IMMEDIATE`, `FIFO`, and `FIFO_RELAXED` but no `MAILBOX`, while a
discrete GPU typically offers all four; the machine this tutorial was tested
on has one of each, and they reported exactly that. Code that assumes
`MAILBOX` exists works on only one of them.

ROADMAP specifies FIFO, which is right for the foundation. But once you
have ImGui sliders driving shader parameters, FIFO's queued frames add latency
you feel on every drag. And a frame that misses a vblank waits for the next
one, so a workload hovering around the refresh interval — a path tracer taking
18 ms at 60 Hz — presents on an uneven 16.7/33.3 ms rhythm that reads as judder.
The other modes fix different halves of that. `MAILBOX` removes the queue's
latency, but it still shows frames only at vblank, so it does not cure the
judder, and when the GPU outpaces the display it renders frames nobody sees.
Only `FIFO_RELAXED` and `IMMEDIATE` stop a late frame waiting, by tearing.

So make the mode a setting rather than a constant. The request comes from
outside — Chapter 5's command line sets the starting mode, Chapter 7's picker
changes it at runtime — and the swapchain honours it when the surface can:

```cpp
// File scope, above the namespace block.
static VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes,
                                          VkPresentModeKHR requested)
{
    for (const VkPresentModeKHR mode : modes)
    {
        if (mode == requested) { return mode; }
    }

    // Not silently something else: say so, and take the one mode that exists
    // everywhere.
    Log::warning(std::format("Present mode {} is not supported here; using FIFO.",
                             string_VkPresentModeKHR(requested)).c_str());
    return VK_PRESENT_MODE_FIFO_KHR;
}
```

It falls back to FIFO, not to the "nearest" mode, on purpose. Substituting
`IMMEDIATE` for a missing `MAILBOX` would trade latency for tearing, and that
is a choice for the person looking at the screen. The warning, the startup log
line, and Chapter 7's panel all show what you actually got.

`setPresentMode` only records the request; the renderer's wrapper of the same
name (Chapter 7) then raises the flag a resize raises, so the next frame
recreates the swapchain. That makes a mode switch a good test of
the recreation path you are about to write.

---

## 4. Choosing the extent

The surface may dictate its image extent, or let the application choose
within reported bounds. The image is measured in framebuffer pixels; GLFW
measures window size in screen coordinates, which on some platforms differ
from pixels on a scaled display.

<a id="ch03-extent"></a>

### Attempt CH03-extent: keep the image matched to the framebuffer

Implement `chooseExtent(capabilities, window)` before opening the answer. Use the
surface's fixed extent when supplied; otherwise clamp the framebuffer's pixel
size to the surface's minimum and maximum, independently on each axis. Work
through a fixed 1280 x 720 extent and a selectable extent whose framebuffer
is 1920 x 1080 but whose maximum width is 1600: the answers must be 1280 x 720
and 1600 x 1080. When you run the class at the end of this chapter, every resize
logs the new size in pixels.

**Acceptance:** The two worked cases return 1280 x 720 and 1600 x 1080; after a resize, the logged extent is the framebuffer's own size in pixels.

**Transfer:** Use a selectable surface whose minimum height exceeds the framebuffer height. Predict the independently clamped width and height before evaluating the helper.

<details>
<summary>Hint 1: find who owns the size decision</summary>

`currentExtent.width == UINT32_MAX` means the application chooses. Every
other value is the driver's decision; do not replace it with GLFW's size.

</details>

<details>
<summary>Hint 2: handle the two cases separately</summary>

Return immediately for a fixed extent. In the other case, query the actual
framebuffer and clamp each dimension. Do not special-case a zero size here:
`recreate()` (section 7) calls this helper itself to detect minimization, and
creates nothing while the answer is zero.

</details>

<details>
<summary>Hint 3: use the pixel query</summary>

Call `glfwGetFramebufferSize`, rather than `glfwGetWindowSize`, then use
`std::clamp` with `minImageExtent` and `maxImageExtent` after converting each
dimension to `uint32_t`.

</details>

<details>
<summary>Worked solution: choosing the extent</summary>

```cpp
// File scope, above the namespace block.
static VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities,
                               GLFWwindow* window)
{
    // A driver that pins the extent reports the value directly.
    if (capabilities.currentExtent.width != UINT32_MAX)
    {
        return capabilities.currentExtent;
    }

    // Otherwise we choose, in PIXELS, not screen coordinates.
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);

    return VkExtent2D{
        .width  = std::clamp(static_cast<uint32_t>(width),
                             capabilities.minImageExtent.width,
                             capabilities.maxImageExtent.width),
        .height = std::clamp(static_cast<uint32_t>(height),
                             capabilities.minImageExtent.height,
                             capabilities.maxImageExtent.height),
    };
}
```

The complete helper and its callers are in
the reference's `Source/PillowFort/VulkanGraphics/VulkanSwapchain.cpp`.

</details>

### The sentinel, and pixels rather than points

Two things:

- `currentExtent.width == UINT32_MAX` is the sentinel for "you decide". Windows
  drivers usually pin the extent, so you may never exercise the other branch
  locally. Write it correctly anyway.
- **`glfwGetFramebufferSize`, never `glfwGetWindowSize`.** On Windows the two
  return the same numbers, because GLFW's screen coordinates are pixels there
  (its Win32 backend implements one with the other). On a scaled macOS or
  Wayland display they differ, and the window size gives you a swapchain
  smaller than the window, which the compositor stretches. It looks like a
  mysterious blur. Asking for pixels is right on every platform.

---

## 5. Image count and usage

**This is `createSwapchain`, part 2**, continuing after the three `choose*`
calls.

```cpp
uint32_t imageCount = capabilities.minImageCount + 1;
if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount)
{
    imageCount = capabilities.maxImageCount;
}
```

`minImageCount + 1` gives the driver one spare so you are not stalled waiting
for the image currently on screen. `maxImageCount == 0` means unlimited.

**This is a request, not a guarantee.** `vkGetSwapchainImagesKHR` may return
more. Always size your per-image arrays from what that call returns, never from
`imageCount`. This matters in Chapter 4, where you allocate one semaphore per
swapchain image.

### The usage flags, which decide what you can do later

```cpp
VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;   // always supported
if ((capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0)
{
    usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
}
```

`COLOR_ATTACHMENT_BIT` is always supported and is what dynamic rendering needs.
`TRANSFER_DST_BIT` is a debugging convenience — it lets `vkCmdClearColorImage`
or `vkCmdBlitImage` write straight into a swapchain image while you test —
requested only when the surface offers it: nothing in this tutorial copies into
the swapchain, since from Chapter 8 on a composite pass draws into it.
`STORAGE_BIT` is deliberately not requested: support depends on the format,
and drivers almost never offer `_SRGB` formats as storage images, so compute
results go to an offscreen image of their own.

---

## 6. Creating the swapchain

**This is `createSwapchain`, part 3 — the end of it.**

```cpp
const VkSwapchainCreateInfoKHR swapchainInfo{
    .sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
    .surface          = m_surface,
    .minImageCount    = imageCount,
    .imageFormat      = surfaceFormat.format,
    .imageColorSpace  = surfaceFormat.colorSpace,
    .imageExtent      = extent,
    .imageArrayLayers = 1,
    .imageUsage       = usage,
    .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
    .preTransform     = capabilities.currentTransform,
    .compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
    .presentMode      = presentMode,
    .clipped          = VK_TRUE,
    .oldSwapchain     = oldSwapchain,     // VK_NULL_HANDLE on first creation
};

VkSwapchainKHR newSwapchain = VK_NULL_HANDLE;
const VkResult result = vkCreateSwapchainKHR(m_device, &swapchainInfo, nullptr, &newSwapchain);
if (result != VK_SUCCESS)
{
    return InitializationResult::failure(
        std::format("vkCreateSwapchainKHR failed: {}", string_VkResult(result)));
}

// Only now, on success, does the new swapchain become the current one.
m_swapchain             = newSwapchain;
m_format                = surfaceFormat.format;
m_extent                = extent;
m_presentMode           = presentMode;
m_supportedPresentModes = presentModes;

uint32_t actualImageCount = 0;
vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualImageCount, nullptr);
m_images.resize(actualImageCount);
vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualImageCount, m_images.data());

Log::info(std::format("Swapchain: {}x{}, {} images, {}, {}, {}", extent.width, extent.height,
                      actualImageCount, string_VkFormat(m_format),
                      string_VkColorSpaceKHR(surfaceFormat.colorSpace),
                      string_VkPresentModeKHR(presentMode)).c_str());
return InitializationResult::success();
```

That log line is this chapter's first exit check, and it is worth keeping: when
a resize goes wrong, the before-and-after swapchain lines are the first thing to
read.

The fields worth understanding rather than copying:

- **`imageSharingMode`** — `EXCLUSIVE` means one queue family owns each image,
  which is correct given one universal queue and is also the faster option.
  `CONCURRENT`, or an explicit ownership transfer, is only needed if graphics
  and present are different families, which Chapter 2's device selection
  rules out: it requires one family that does graphics, compute and present.
- **`preTransform`** — pass through `currentTransform`. On desktop it is
  `IDENTITY`, so this changes nothing. On a rotated phone or tablet it is a
  rotation, and passing `IDENTITY` there instead makes the compositor rotate
  every frame in an extra pass.
- **`clipped = VK_TRUE`** — the driver may skip shading pixels hidden by
  another window. Only set `VK_FALSE` if you read back the presented image.
- **`oldSwapchain`** — retires the old swapchain: nothing more can be
  acquired from it, images already acquired from it may still be presented,
  and the driver may reuse its memory for the new one. That is what lets an
  engine recreate without idling the GPU; this chapter idles first anyway
  (section 7), so here the gain is the reuse. The old swapchain is retired even
  if creation fails, and you still must destroy the handle yourself
  afterwards; passing it here does not transfer ownership.

Then a view for each image — **this is `createImageViews`**, with its
counterpart beside it:

```cpp
InitializationResult VulkanSwapchain::createImageViews()
{
    m_imageViews.resize(m_images.size(), VK_NULL_HANDLE);
    for (size_t i = 0; i < m_images.size(); ++i)
    {
        const VkImageViewCreateInfo viewInfo{
            .sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image    = m_images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format   = m_format,
            .subresourceRange = {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel   = 0,
                .levelCount     = 1,
                .baseArrayLayer = 0,
                .layerCount     = 1,
            },
        };
        VkImageView view = VK_NULL_HANDLE;
        const VkResult result = vkCreateImageView(m_device, &viewInfo, nullptr, &view);
        if (result != VK_SUCCESS)
        {
            return InitializationResult::failure(
                std::format("vkCreateImageView failed: {}", string_VkResult(result)));
        }
        m_imageViews[i] = view;
    }
    return InitializationResult::success();
}

void VulkanSwapchain::destroyImageViews()
{
    for (VkImageView view : m_imageViews)
    {
        if (view != VK_NULL_HANDLE) { vkDestroyImageView(m_device, view, nullptr); }
    }
    m_imageViews.clear();
}
```

The images belong to the swapchain and must not be destroyed. The **views are
yours** and must be destroyed on every recreation. The null check in
`destroyImageViews` is for the case where `createImageViews` failed halfway.
The local `view` enters the vector only on success, leaving the failing slot null.

---

## 7. Recreation

Recreation is triggered from three places, and missing any one produces a bug
that only appears sometimes. The first two are in the renderer's `drawFrame`,
which Chapter 4, section 4 writes out in full; they reach `recreate()` through
`recreateSwapchain`, the renderer's one-line wrapper around it, which gives
Chapter 8 a single place to rebuild everything else sized from the window.

1. **`VK_ERROR_OUT_OF_DATE_KHR` from acquire.** The surface changed and the
   swapchain is unusable. You must recreate and skip the frame. Crucially, on
   this path the acquire semaphore was *not* signalled, so you must not submit
   anything that waits on it.
2. **`VK_ERROR_OUT_OF_DATE_KHR` or `VK_SUBOPTIMAL_KHR` from present.**
   `SUBOPTIMAL` means it still worked but no longer matches the surface —
   handle it after presenting, not by skipping. Acquire can return
   `SUBOPTIMAL` too; its image is still usable, so that frame is drawn and
   presented rather than skipped.
3. **The GLFW framebuffer-size callback.** Some drivers never report
   out-of-date on resize, so without this you get a stretched image on those
   machines. The `Window` module owns the callback and queues the event; the
   renderer reads a flag, and clears it only once a recreation succeeds, so a
   resize that arrives while minimized is retried when the window has a size.

Section 3's present-mode switch is not a fourth path: it raises the same flag.

### `recreate()`, and handling zero size

```cpp
RecreateResult VulkanSwapchain::recreate()
{
    vkDeviceWaitIdle(m_device);

    // Minimized. A zero-sized swapchain is invalid, so there is nothing to
    // build - and nothing is torn down either, so the old swapchain stays
    // valid until there is something to replace it with.
    //
    // Ask the surface, through the same chooseExtent createSwapchain is about
    // to call, rather than glfwGetFramebufferSize: on Windows a minimized
    // surface reports a 0x0 currentExtent, and the two sources can briefly
    // disagree around a minimize. Asking immediately before creating keeps
    // them from disagreeing about the one value that matters.
    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &capabilities);
    const VkExtent2D extent = chooseExtent(capabilities, m_window);
    if (extent.width == 0 || extent.height == 0) { return RecreateResult::Minimized; }

    destroyImageViews();

    const VkSwapchainKHR oldSwapchain = m_swapchain;
    const InitializationResult result = createSwapchain(oldSwapchain);
    vkDestroySwapchainKHR(m_device, oldSwapchain, nullptr);
    if (!result)
    {
        m_swapchain = VK_NULL_HANDLE;           // createSwapchain left it pointing at the old one
        Log::error(result.message());
        return RecreateResult::Failed;
    }

    if (const auto viewResult = createImageViews(); !viewResult)
    {
        Log::error(viewResult.message());
        return RecreateResult::Failed;
    }
    return RecreateResult::Recreated;
}
```

**Everything sized from the image count gets rebuilt here.** Today that is the
views. Chapter 4 adds a second vector, and it is easy to forget here, because a
resize usually returns the same image count: the stale one keeps working until the
day it does not.

**`recreate()` does not wait while minimized; it reports it.** The waiting —
`glfwWaitEvents` until the window has a size again — belongs in the frame loop
(Chapter 5, section 3), not here. The difference matters: a wait loop inside
`recreate()` never looks at `glfwWindowShouldClose`, so closing the app from
the taskbar while it is minimized hangs it forever. In the frame loop, the same
wait sits right beside the close check. Either way `glfwWaitEvents` sleeps until
an event arrives, which is the difference between an idle minimized app and one
pinning a core — ROADMAP's "wait instead of spinning" check.

`vkDeviceWaitIdle` before destroying is the blunt instrument. It is correct and
it costs a pipeline flush during an operation the user perceives as a resize,
which is fine. Finer-grained recreation using per-frame fences is a later
optimization with real correctness risk; do not start there.

This version ignores the wait's own result, and that is a known gap:
`vkDeviceWaitIdle` can fail, and destroying objects after a failed wait may
free something the GPU is still using. Chapter 8, section 2 replaces the first
line with `requireSafeDeviceIdle`: on device loss `recreate()` returns
`Failed` without building anything, and on any other failure the process stops
before anything is destroyed.

---

## 8. Shutdown

**This is `shutdown`.** It runs before `VulkanInstance::Shutdown`, because the
swapchain is created from the device and the surface that function destroys.

```cpp
void VulkanSwapchain::shutdown()
{
    // The caller has already run vkDeviceWaitIdle.
    destroyImageViews();
    if (m_swapchain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
    m_images.clear();
}
```

---

## Exit check

Regenerate (two new files), then build with no errors or warnings. Then run the
class, from Chapter 2's `main`: after the `VulkanInstance`, a `VulkanSwapchain`,
with FIFO; in the loop, one `recreate` when the drained list holds a resize, and only
one, however many it holds; at the end, its `shutdown` before the instance's.

<details>
<summary>One way to do it</summary>

`main` includes `PillowFort/VulkanGraphics/VulkanSwapchain.h`. After
`vulkan.Initialize`:

```cpp
    vulkan_graphics::VulkanSwapchain swapchain;
    if (const auto result = swapchain.initialize(vulkan, window.handle(), VK_PRESENT_MODE_FIFO_KHR); !result)
    {
        Log::error(result.message());
        swapchain.shutdown();
        vulkan.Shutdown();
        window.shutdown();
        return 1;
    }
```

In the loop, in place of the one that logs:

```cpp
        bool resized = false;
        for (const window::Event& event : window.drainEvents())
        {
            if (event.kind == window::EventKind::FramebufferResized) { resized = true; }
        }
        if (resized && swapchain.recreate() == vulkan_graphics::RecreateResult::Failed) { break; }
```

And after the loop, first of the three:

```cpp
    swapchain.shutdown();
```

Nothing was ever submitted to the GPU, so there is nothing to wait for before that.

</details>

Nothing is drawn yet, so the window stays empty, white or black. The log is what you
watch:

- [ ] Startup logs the chosen format, color space, present mode, extent, and
      actual image count.
- [ ] Dragging the window's edge logs one new swapchain, when you let go, with the
      new size, and no validation errors.
- [ ] Minimizing drops CPU usage to near zero, restoring resumes cleanly, and
      closing from the taskbar while minimized exits.
- [ ] `VK_PRESENT_MODE_IMMEDIATE_KHR` in place of FIFO is used if the surface offers
      it. A mode it lacks logs the warning and runs on FIFO. (From Chapter 5 on the
      mode comes from the command line, as `--present`.)

Two things wait: a switch of the present mode while the program runs, for Chapter 7's
picker; and that the picture is never stretched, for Chapter 10, whose cubes would show
it.

Next: [04 — Commands and Synchronization](04-Commands-And-Synchronization.md)
