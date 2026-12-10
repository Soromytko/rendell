# What is Rendell?

Rendell is a cross-platform rendering library. Rendell does not impose its own data formats (e.g., shader language, images, etc.), by creating a black box. Its task is to be clear and provide a convenient and cross-platform API.

# Build

```
cd build
cmake ..
cmake --build .
```

# How to use Rendell?

To use [Rendell](https://github.com/Soromytko/rendell) in your own project
clone this repository into your project folder and add the following code to your CMakeLists.txt file:

```
add_subdirectory(rendell)
target_link_libraries(${EXE_NAME} rendell)
```

## Rendell-UI sample

This is a sample of drawing a triangle using [Rendell](https://github.com/Soromytko/rendell) and [Rendell-UI](https://github.com/Soromytko/rendell-ui).

```
#include <rendell/rendell.h>
#include <rendell_ui/rendell_ui.h>

std::vector<uint32_t> indices{ 0, 1, 2 };
std::vector<float> vertices{
	-0.5f, -0.5f, 0.0f,		1.0, 0.0, 0.0,
	0.5f, -0.5f, 0.0f,		0.0, 1.0, 0.0,
	0.0f, 0.5f, 0.0f,		0.0, 0.0, 1.0,
};
rendell::VertexBufferLayout vertexLayout{ rendell::ShaderDataType::float3, false, 0 };
rendell::VertexBufferLayout colorLayout{ rendell::ShaderDataType::float3, false, 1 };

std::string vertSrc = R"(
	#version 330 core
	layout (location = 0) in vec3 aPos;
	layout (location = 1) in vec3 aColor;
	out vec3 vColor;
	void main()
	{
		vColor = aColor;
		gl_Position = vec4(aPos, 1.0);
	}
)";

std::string fragSrc = R"(
	out vec4 FragColor;
	in vec3 vColor;
	void main()
	{
		FragColor = vec4(vColor, 1.0f);
	}
)";

bool initRendell(rendell_ui::WindowSharedPtr window)
{
	rendell::Initer initer;
	initer.nativeWindowHandle = window->getNativeWindowHandle();
	initer.x11Display = window->getX11Display();
	return rendell::init(initer);
}

int main(void)
{
	// Create Window
	rendell_ui::WindowSharedPtr window;
	window = rendell_ui::makeWindow(600, 400, "Hello from Rendell and Rendell-UI");

	if (!initRendell(window)) {
		std::cerr << "Failed to initialize Rendell" << std::endl;
		return -1;
	}

	if (!rendell_ui::init()) {
		std::cerr << "Failed to initialize Rendell-UI" << std::endl;
		rendell::release();
		return -1;
	}

	// Create index buffer
	const auto indexBuffer = rendell::createIndexBuffer(indices);

	// Create vertex buffer and layouts
	const auto vertexBuffer = rendell::createVertexBuffer(vertices);
	vertexBuffer->setLayouts({ vertexLayout, colorLayout });

	// Create vertex array
	const auto vertexArray = rendell::createVertexArray(indexBuffer, { vertexBuffer });

	// Create and prepare shader program
	const auto shaderProgram = rendell::createShaderProgram(vertSrc, fragSrc);
	std::string infoLog;
	if (!shaderProgram->compile(&infoLog)) {
		std::cerr << infoLog << std::endl;
		rendell_ui::release();
		rendell::release();
		return -1;
	}
	if (!shaderProgram->link(&infoLog)) {
		std::cerr << infoLog << std::endl;
		rendell_ui::release();
		rendell::release();
		return -1;
	}
	shaderProgram->freeSrc();

	while (window->isOpen()) {
		rendell::clearColor(0, 0, 0, 1);

		// Draw triangle with Rendell
		vertexArray->bind();
		shaderProgram->bind();
		rendell::drawTriangleElements(indexBuffer->getIndices().size());

		rendell::swapBuffers();

		window->processEvents();
	}

	rendell_ui::release();
	rendell::release();
	return 0;
}
```

## GLFW sample

Rendell can be used with libraries that can open an operating system window (like GLFW and SDL2). But note that Rendell creates its own rendering context.

This is a sample of drawing a triangle using [Rendell](https://github.com/Soromytko/rendell) and [GLFW](https://github.com/glfw/glfw).

### Triangle

```
#include <iostream>
#include <array>
#include <string>

#include <rendell/Instance.h>
#include <rendell/consts.h>
#include <rendell/ResourceIdGuard.h>

// GLFW specifics
#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#elif defined(__linux__)
#define GLFW_EXPOSE_NATIVE_X11
#endif
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

constexpr auto kIndices = std::to_array<uint32_t>({ 0, 1, 2 });
constexpr auto kVertices = std::to_array<float>({
	// Vertices
	-0.5f, -0.5f, 0.0f,
	1.0f, 0.0f, 0.0f,
	0.5f, -0.5f, 0.0f,
	// Colors
	0.0f, 1.0f, 0.0f,
	0.0f, 0.5f, 0.0f,
});
static const std::string kVertSrc = R"(
	#version 450 core
	layout (location = 0) in vec3 aPos;
	layout (location = 1) in vec3 aColor;
	out vec3 vColor;
	void main()
	{
		vColor = aColor;
		gl_Position = vec4(aPos, 1.0);
	}
)";

static const std::string kFragSrc = R"(
    #version 450 core
	out vec4 FragColor;
	in vec3 vColor;
	void main()
	{
		FragColor = vec4(vColor, 1.0f);
	}
)";

void shaderCallback(bool success, const std::string& infoLog)
{
	std::cout << infoLog << std::endl;
	assert(success);
}

std::unique_ptr<rendell::Instance> createRendell()
{
	rendell::Initer initer{ .api = rendell::SpecificationAPI::OpenGL45, .useSeparateRenderThread = false, };
	auto rendellInstance = std::make_unique<rendell::Instance>(initer);
	return rendellInstance;
}

rendell::NativeViewId registerNativeView(GLFWwindow* window, rendell::Instance& rendellInstance)
{
	rendell::NativeView nativeView;
	nativeView.nativeWindowHandle = (void*)glfwGetWin32Window(window);
	return rendellInstance.registerNativeView(nativeView);
}

int run(GLFWwindow* window, rendell::Instance& rendellInstance, rendell::NativeViewId nativeViewId)
{
	auto resourceScope = rendellInstance.beginResourceScope(nativeViewId);

	const auto indexBuffer = resourceScope->createIndexBufferGuard(kIndices.data(), kIndices.size());
	const auto vertexBuffer = resourceScope->createVertexBufferGuard(kVertices.data(), kVertices.size());
	const auto vertexAssembly = resourceScope->createVertexAssemblyGuard(
		indexBuffer.getId(),
		std::vector{ vertexBuffer.getId() },
		std::vector{ rendell::VertexLayout()
						.addAttribute(0, rendell::ShaderDataType::float3, false, 0)
						.addAttribute(1, rendell::ShaderDataType::float3, false, 0) });

	// Create shader program
	const auto vertexShader = resourceScope->createVertexShaderGuard(kVertSrc, shaderCallback);
	const auto fragmentShader = resourceScope->createFragmentShaderGuard(kFragSrc, shaderCallback);
	const auto shaderProgram =
		resourceScope->createShaderProgramGuard(vertexShader.getId(), fragmentShader.getId(), shaderCallback);

	// End resource scope forcefly
	rendellInstance.endScope(std::move(resourceScope));

	while (!glfwWindowShouldClose(window))
	{
		// Rendering
		{
			auto renderScope = rendellInstance.beginRenderScope(nativeViewId);
			renderScope->setClearBits(rendell::c::colorBufferBit);
			renderScope->setClearColor(0, 0, 0, 1);

			// Draw triangle with Rendell
			renderScope->setVertexAssembly(vertexAssembly.getId());
			renderScope->setShaderProgram(shaderProgram.getId());
			renderScope->submit(rendell::DrawMode::Elements, rendell::PrimitiveTopology::Triangles);
		}

		rendellInstance.renderFrame(nativeViewId);

		glfwPollEvents();
	}

	return 0;
}

int main(void)
{
#if defined(__linux__)
	glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
	if (!glfwInit())
	{
		std::cerr << "Failed to initialize GLFW" << std::endl;
		return -1;
	}

	// Disable automatic context creation
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	GLFWwindow* window = glfwCreateWindow(640, 480, "Hello from Rendell and GLFW", NULL, NULL);
	if (!window)
	{
		std::cerr << "Failed to open GLFW window" << std::endl;
		return -1;
	}

	auto rendellInstance = createRendell();
	if (!rendellInstance)
	{
		std::cerr << "Failed to initialize Rendell" << std::endl;
		return -1;
	}

	auto nativeViewId = registerNativeView(window, *rendellInstance);
	if (!nativeViewId)
	{
		std::cerr << "Failed to register native view" << std::endl;
		return -1;
	}

	const int result = run(window, *rendellInstance, nativeViewId);
	glfwTerminate();

	return result;
}
```

### Cube
```

#include <iostream>
#include <array>
#include <string>
#include <memory>
#include <cassert>
#include <vector>
#include <chrono>
#include <thread>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <rendell/Instance.h>
#include <rendell/consts.h>
#include <rendell/ResourceIdGuard.h>

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#elif defined(__linux__)
#define GLFW_EXPOSE_NATIVE_X11
#endif

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

// 8 vertices, each containing position and color
constexpr auto kVertices = std::to_array<float>({
    // Position              // Color
    -0.5f, -0.5f, -0.5f,      1, 0, 0,
     0.5f, -0.5f, -0.5f,      0, 1, 0,
     0.5f,  0.5f, -0.5f,      0, 0, 1,
    -0.5f,  0.5f, -0.5f,      1, 1, 0,

    -0.5f, -0.5f,  0.5f,      1, 0, 1,
     0.5f, -0.5f,  0.5f,      0, 1, 1,
     0.5f,  0.5f,  0.5f,      1, 1, 1,
    -0.5f,  0.5f,  0.5f,      0.5f, 0.5f, 0.5f,
    });

// 6 faces * 2 triangles * 3 indices
constexpr auto kIndices = std::to_array<uint32_t>({
    0, 2, 1,  0, 3, 2, // Back
    4, 5, 6,  4, 6, 7, // Front
    0, 4, 7,  0, 7, 3, // Left
    1, 2, 6,  1, 6, 5, // Right
    0, 1, 5,  0, 5, 4, // Bottom
    3, 7, 6,  3, 6, 2, // Top
    });

static const std::string kVertSrc = R"(
    #version 450 core

    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;

    out vec3 vColor;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProjection;

    void main()
    {
        vColor = aColor;

        gl_Position =
            uProjection *
            uView *
            uModel *
            vec4(aPos, 1.0);
    }
)";

static const std::string kFragSrc = R"(
    #version 450 core

    in vec3 vColor;
    out vec4 FragColor;

    void main()
    {
        FragColor = vec4(vColor, 1.0);
    }
)";

void shaderCallback(bool success, const std::string& infoLog)
{
    std::cout << infoLog << std::endl;
    assert(success);
}

std::unique_ptr<rendell::Instance> createRendell()
{
    rendell::Initer initer{
        .api = rendell::SpecificationAPI::OpenGL45,
        .useSeparateRenderThread = false,
    };

    return std::make_unique<rendell::Instance>(initer);
}

rendell::NativeViewId registerNativeView(
    GLFWwindow* window,
    rendell::Instance& instance)
{
    rendell::NativeView nativeView;

#if defined(_WIN32)
    nativeView.nativeWindowHandle =
        (void*)glfwGetWin32Window(window);
#elif defined(__linux__)
    nativeView.nativeWindowHandle =
        (void*)glfwGetX11Window(window);
#endif

    return instance.registerNativeView(nativeView);
}

int run(GLFWwindow* window, rendell::Instance& instance, rendell::NativeViewId nativeViewId)
{
    auto resourceScope = instance.beginResourceScope(nativeViewId);

    const auto indexBuffer = resourceScope->createIndexBufferGuard(kIndices.data(), kIndices.size());
    const auto vertexBuffer = resourceScope->createVertexBufferGuard(kVertices.data(), kVertices.size());
    const auto vertexAssembly =
        resourceScope->createVertexAssemblyGuard(
            indexBuffer.getId(),
            std::vector{ vertexBuffer.getId() },
            std::vector{
                rendell::VertexLayout()
                    .addAttribute(0, rendell::ShaderDataType::float3, false, 0)
                    .addAttribute(1, rendell::ShaderDataType::float3, false, 0)
            });

    const auto vertexShader = resourceScope->createVertexShaderGuard(kVertSrc, shaderCallback);
    const auto fragmentShader = resourceScope->createFragmentShaderGuard(kFragSrc, shaderCallback);
    const auto shaderProgram = resourceScope->createShaderProgramGuard(vertexShader.getId(), fragmentShader.getId(), shaderCallback);

    const auto modelUniform = resourceScope->createUniformMat4Guard("uModel");
    const auto viewUniform = resourceScope->createUniformMat4Guard("uView");
    const auto projectionUniform = resourceScope->createUniformMat4Guard("uProjection");

    instance.endScope(std::move(resourceScope));

    // Camera
    const glm::mat4 view = glm::lookAt(
        glm::vec3(2.0f, 2.0f, 3.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    float angle = 0.0f;

    constexpr double targetFPS = 60.0;
    const auto frameDuration =
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(1.0 / targetFPS));
    auto nextFrame = std::chrono::steady_clock::now();

    while (!glfwWindowShouldClose(window))
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        if (width == 0 || height == 0)
        {
            glfwPollEvents();
            continue;
        }

        const glm::mat4 model = glm::rotate(
            glm::mat4(1.0f),
            glm::radians(angle),
            glm::vec3(0.5f, 1.0f, 0.0f));

        const glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            static_cast<float>(width) / height,
            0.1f,
            100.0f
        );

        // Rendering
        {
            auto renderScope = instance.beginRenderScope(nativeViewId);

            renderScope->setViewport(0, 0, static_cast<uint32_t>(width), static_cast<uint32_t>(height));

            renderScope->setClearBits(rendell::c::colorBufferBit | rendell::c::depthBufferBit);
            renderScope->setClearColor(0.05f, 0.05f, 0.1f, 1.0f);

            renderScope->setVertexAssembly(vertexAssembly.getId());
            renderScope->setShaderProgram(shaderProgram.getId());

            renderScope->setUniform(modelUniform.getId(), glm::value_ptr(model));
            renderScope->setUniform(viewUniform.getId(), glm::value_ptr(view));
            renderScope->setUniform(projectionUniform.getId(), glm::value_ptr(projection));

            renderScope->submit(rendell::DrawMode::Elements, rendell::PrimitiveTopology::Triangles);
        }

        instance.renderFrame(nativeViewId);

        angle += 1.0f;

        glfwPollEvents();

        // FPS limiting
        nextFrame += frameDuration;
        std::this_thread::sleep_until(nextFrame);
        const auto now = std::chrono::steady_clock::now();
        if (now > nextFrame) {
            nextFrame = now;
        }
    }

    return 0;
}

int main()
{
#if defined(__linux__)
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    GLFWwindow* window = glfwCreateWindow(
        640, 480,
        "Rendell - Rotating Cube",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to open GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    auto rendellInstance = createRendell();

    if (!rendellInstance)
    {
        std::cerr << "Failed to initialize Rendell" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    auto nativeViewId =
        registerNativeView(window, *rendellInstance);

    if (!nativeViewId)
    {
        std::cerr << "Failed to register native view" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    const int result =
        run(window, *rendellInstance, nativeViewId);

    glfwDestroyWindow(window);
    glfwTerminate();

    return result;
}

```