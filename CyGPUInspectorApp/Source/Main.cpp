// CyGPUInspectorApp — Win32 + D3D11 + Dear ImGui host.
//
// The application renders with D3D11 for one reason beyond the UI itself: it has to open the
// textures the add-on shares from the game process and display them without a CPU round trip
// (milestone 3). Everything else lives in Application.
//
// Copyright (C) 2026 Cyberalien. Licensed under the GNU AGPL v3 or later.
#include "App/Application.hpp"
#include "InstallerService.hpp"
#include "InsightSession.hpp"
#include <CyGPUInspectorCore/ApplicationPaths.hpp>
#include "Resource.h"

#include <CyGPUInspectorCore/Version.hpp>
#include <cyui/Core.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <d3d11.h>
#include <dxgi1_6.h>
#include <wincodec.h>
#include <tchar.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <shellapi.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
	ID3D11Device *g_device = nullptr;
	ID3D11DeviceContext *g_context = nullptr;
	IDXGISwapChain *g_swapchain = nullptr;
	ID3D11RenderTargetView *g_render_target = nullptr;
	bool g_swapchain_occluded = false;
	UINT g_resize_width = 0;
	UINT g_resize_height = 0;
	cygi::Application* g_application = nullptr;

	void CreateRenderTarget()
	{
		ID3D11Texture2D *back_buffer = nullptr;
		if (SUCCEEDED(g_swapchain->GetBuffer(0, IID_PPV_ARGS(&back_buffer))) && back_buffer != nullptr)
		{
			g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target);
			back_buffer->Release();
		}
	}

	void CleanupRenderTarget()
	{
		if (g_render_target != nullptr)
		{
			g_render_target->Release();
			g_render_target = nullptr;
		}
	}

	// The adapter the interface renders with, for the preview to compare with the game's.
	std::string g_adapter_name;

	// A shared texture can only be opened on the adapter that created it, and games run on the
	// high performance one. Letting Windows pick "the default" put this application on the
	// integrated GPU of a machine that has two, where no preview of the game could ever open.
	IDXGIAdapter *HighPerformanceAdapter()
	{
		IDXGIFactory6 *factory = nullptr;
		if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
			return nullptr;
		IDXGIAdapter *adapter = nullptr;
		if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))
			adapter = nullptr;
		factory->Release();
		return adapter;
	}

	std::string AdapterNameOf(ID3D11Device *device)
	{
		std::string name;
		IDXGIDevice *dxgi_device = nullptr;
		if (device == nullptr || FAILED(device->QueryInterface(IID_PPV_ARGS(&dxgi_device))))
			return name;
		IDXGIAdapter *adapter = nullptr;
		if (SUCCEEDED(dxgi_device->GetAdapter(&adapter)))
		{
			DXGI_ADAPTER_DESC desc = {};
			if (SUCCEEDED(adapter->GetDesc(&desc)))
			{
				const int length = WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nullptr, 0, nullptr, nullptr);
				if (length > 1)
				{
					name.resize(static_cast<size_t>(length) - 1);
					WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name.data(), length, nullptr, nullptr);
				}
			}
			adapter->Release();
		}
		dxgi_device->Release();
		return name;
	}

	// The logo drawn in the interface, decoded from the PNG embedded in the executable, so it is
	// there whatever folder the executable was copied to. nullptr if anything fails: the interface
	// only loses a picture.
	ID3D11ShaderResourceView *LoadLogo(HINSTANCE instance, ID3D11Device *device)
	{
		const HRSRC found = FindResourceW(instance, MAKEINTRESOURCEW(IDR_LOGO_PNG), MAKEINTRESOURCEW(10));
		const HGLOBAL loaded = found != nullptr ? LoadResource(instance, found) : nullptr;
		const void *bytes = loaded != nullptr ? LockResource(loaded) : nullptr;
		const DWORD size = found != nullptr ? SizeofResource(instance, found) : 0;
		if (bytes == nullptr || size == 0 || device == nullptr)
			return nullptr;

		const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		ID3D11ShaderResourceView *view = nullptr;
		IWICImagingFactory *factory = nullptr;
		IWICStream *stream = nullptr;
		IWICBitmapDecoder *decoder = nullptr;
		IWICBitmapFrameDecode *frame = nullptr;
		IWICFormatConverter *converter = nullptr;
		do
		{
			if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
			    FAILED(factory->CreateStream(&stream)) ||
			    FAILED(stream->InitializeFromMemory(static_cast<BYTE *>(const_cast<void *>(bytes)), size)) ||
			    FAILED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
			    FAILED(decoder->GetFrame(0, &frame)) ||
			    FAILED(factory->CreateFormatConverter(&converter)) ||
			    FAILED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr,
			                                 0.0, WICBitmapPaletteTypeCustom)))
				break;

			UINT width = 0;
			UINT height = 0;
			converter->GetSize(&width, &height);
			std::vector<BYTE> pixels(static_cast<size_t>(width) * height * 4);
			if (FAILED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
				break;

			D3D11_TEXTURE2D_DESC desc = {};
			desc.Width = width;
			desc.Height = height;
			desc.MipLevels = 1;
			desc.ArraySize = 1;
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.SampleDesc.Count = 1;
			desc.Usage = D3D11_USAGE_IMMUTABLE;
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			const D3D11_SUBRESOURCE_DATA data = { pixels.data(), width * 4, 0 };
			ID3D11Texture2D *texture = nullptr;
			if (SUCCEEDED(device->CreateTexture2D(&desc, &data, &texture)))
			{
				device->CreateShaderResourceView(texture, nullptr, &view);
				texture->Release();
			}
		} while (false);

		if (converter != nullptr) converter->Release();
		if (frame != nullptr) frame->Release();
		if (decoder != nullptr) decoder->Release();
		if (stream != nullptr) stream->Release();
		if (factory != nullptr) factory->Release();
		if (SUCCEEDED(com))
			CoUninitialize();
		return view;
	}

	bool CreateDeviceD3D(HWND window)
	{
		DXGI_SWAP_CHAIN_DESC desc = {};
		desc.BufferCount = 2;
		desc.BufferDesc.Width = 0;
		desc.BufferDesc.Height = 0;
		desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.BufferDesc.RefreshRate.Numerator = 60;
		desc.BufferDesc.RefreshRate.Denominator = 1;
		desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.OutputWindow = window;
		desc.SampleDesc.Count = 1;
		desc.Windowed = TRUE;
		desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

		const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
		D3D_FEATURE_LEVEL obtained = D3D_FEATURE_LEVEL_11_0;

		HRESULT hr = E_FAIL;
		if (IDXGIAdapter *adapter = HighPerformanceAdapter())
		{
			hr = D3D11CreateDeviceAndSwapChain(adapter, D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, levels,
				static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &desc, &g_swapchain, &g_device, &obtained,
				&g_context);
			adapter->Release();
		}
		if (FAILED(hr))
			hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels,
				static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &desc, &g_swapchain, &g_device, &obtained,
				&g_context);
		if (hr == DXGI_ERROR_UNSUPPORTED)
		{
			hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels,
				static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &desc, &g_swapchain, &g_device, &obtained,
				&g_context);
		}
		if (FAILED(hr))
			return false;

		g_adapter_name = AdapterNameOf(g_device);
		CreateRenderTarget();
		return true;
	}

	void CleanupDeviceD3D()
	{
		CleanupRenderTarget();
		if (g_swapchain != nullptr) { g_swapchain->Release(); g_swapchain = nullptr; }
		if (g_context != nullptr) { g_context->Release(); g_context = nullptr; }
		if (g_device != nullptr) { g_device->Release(); g_device = nullptr; }
	}

	// Render verification captures the application's actual back buffer, even without a visible
	// desktop. No screen scraping or user input is involved, and no layout is saved in this mode.
	bool SaveUiCapture(const std::filesystem::path &path)
	{
		ID3D11Texture2D *back_buffer = nullptr;
		if (FAILED(g_swapchain->GetBuffer(0, IID_PPV_ARGS(&back_buffer))))
			return false;
		D3D11_TEXTURE2D_DESC desc = {};
		back_buffer->GetDesc(&desc);
		desc.Usage = D3D11_USAGE_STAGING;
		desc.BindFlags = 0;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		desc.MiscFlags = 0;
		ID3D11Texture2D *staging = nullptr;
		const HRESULT created = g_device->CreateTexture2D(&desc, nullptr, &staging);
		if (SUCCEEDED(created))
			g_context->CopyResource(staging, back_buffer);
		back_buffer->Release();
		if (FAILED(created))
			return false;
		D3D11_MAPPED_SUBRESOURCE mapped = {};
		if (FAILED(g_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped)))
		{
			staging->Release();
			return false;
		}
		BITMAPINFOHEADER info = {};
		info.biSize = sizeof(info);
		info.biWidth = static_cast<LONG>(desc.Width);
		info.biHeight = -static_cast<LONG>(desc.Height);
		info.biPlanes = 1;
		info.biBitCount = 32;
		info.biSizeImage = desc.Width * desc.Height * 4;
		BITMAPFILEHEADER header = {};
		header.bfType = 0x4d42;
		header.bfOffBits = sizeof(header) + sizeof(info);
		header.bfSize = header.bfOffBits + info.biSizeImage;
		std::ofstream file(path, std::ios::binary);
		file.write(reinterpret_cast<const char *>(&header), sizeof(header));
		file.write(reinterpret_cast<const char *>(&info), sizeof(info));
		std::vector<uint8_t> row(static_cast<size_t>(desc.Width) * 4);
		for (UINT y = 0; y < desc.Height; ++y)
		{
			const auto *source = static_cast<const uint8_t *>(mapped.pData) + static_cast<size_t>(y) * mapped.RowPitch;
			for (UINT x = 0; x < desc.Width; ++x)
			{
				row[x * 4] = source[x * 4 + 2];
				row[x * 4 + 1] = source[x * 4 + 1];
				row[x * 4 + 2] = source[x * 4];
				row[x * 4 + 3] = 255;
			}
			file.write(reinterpret_cast<const char *>(row.data()), static_cast<std::streamsize>(row.size()));
		}
		g_context->Unmap(staging, 0);
		staging->Release();
		return file.good();
	}
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	LRESULT WINAPI WndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
	{
		if (ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam))
			return true;

		switch (message)
		{
        case WM_CLOSE:
            if (g_application) {
                std::string error;
                if (!g_application->RequestSafeExit(error))
                    MessageBoxA(window, error.c_str(), "CyGPUInspector - close deferred", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            break;
		case WM_SIZE:
			if (wparam == SIZE_MINIMIZED)
				return 0;
			g_resize_width = static_cast<UINT>(LOWORD(lparam));
			g_resize_height = static_cast<UINT>(HIWORD(lparam));
			return 0;
		case WM_SYSCOMMAND:
			if ((wparam & 0xfff0) == SC_KEYMENU) // disable the ALT application menu
				return 0;
			break;
		case WM_DPICHANGED:
		{
			const RECT &rect = *reinterpret_cast<const RECT *>(lparam);
			SetWindowPos(window, nullptr, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
				SWP_NOZORDER | SWP_NOACTIVATE);
			return 0;
		}
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		default:
			break;
		}
		return DefWindowProcW(window, message, wparam, lparam);
	}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int)
{
    cygi::InsightSession insight;
    CYMCP_INSIGHT_SCOPE("CyGPUInspector/Application");
    cygi::ApplicationPaths paths;
    try { paths = cygi::CurrentApplicationPaths(); }
    catch (const std::exception& e) { MessageBoxA(nullptr, e.what(), "CyGPUInspector - installation repair", MB_OK | MB_ICONERROR); return 2; }
    cygi::InstallerService installer(paths.installation);
    installer.Start();
	ImGui_ImplWin32_EnableDpiAwareness();
	std::filesystem::path ui_capture;
	if (int count = 0; LPWSTR *args = CommandLineToArgvW(GetCommandLineW(), &count))
	{
		for (int i = 1; i < count; ++i)
			if (std::wstring(args[i]).rfind(L"--capture-ui=", 0) == 0)
				ui_capture = std::wstring(args[i]).substr(13);
		LocalFree(args);
	}
	// The logo in the title bar and the taskbar, at the sizes each of them asks for.
	const HICON icon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_CYGPUINSPECTOR), IMAGE_ICON,
		GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
	const HICON small_icon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_CYGPUINSPECTOR), IMAGE_ICON,
		GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
	WNDCLASSEXW window_class = { sizeof(window_class), CS_CLASSDC, WndProc, 0L, 0L, instance, icon, nullptr,
		nullptr, nullptr, L"CyGPUInspectorApp", small_icon };
	RegisterClassExW(&window_class);

	const HWND window = CreateWindowW(window_class.lpszClassName,
		L"CyGPUInspector " CYGI_VERSION_STRING L" — GPU frame, shader and resource inspector",
		WS_OVERLAPPEDWINDOW, 80, 60, 1760, 1000, nullptr, nullptr, instance, nullptr);

	if (!CreateDeviceD3D(window))
	{
		CleanupDeviceD3D();
		UnregisterClassW(window_class.lpszClassName, instance);
		MessageBoxW(nullptr, L"Direct3D 11 could not be initialized.", L"CyGPUInspector", MB_ICONERROR);
		return 1;
	}

	if (ui_capture.empty())
		ShowWindow(window, SW_SHOWDEFAULT);
	UpdateWindow(window);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable; // multi monitor: panels can leave the window
	// Beside the executable rather than in the working directory, so the layout follows the
	// application however it was started. ImGui keeps the pointer, so the string has to outlive
	// this scope.
	static std::string ini_path = [] {
        std::error_code error;
        std::filesystem::create_directories(cygi::CurrentApplicationPaths().config, error);
        return (cygi::CurrentApplicationPaths().config / "CyGPUInspectorApp.ini").string();
	}();
	io.IniFilename = ini_path.c_str();                  // the layout the user builds is remembered
	std::string ui_diagnostics;
	if (!ui_capture.empty())
	{
		io.IniFilename = nullptr;
		io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;
		io.ConfigErrorRecoveryEnableAssert = false;
		ImGui::GetCurrentContext()->ErrorCallbackUserData = &ui_diagnostics;
		ImGui::GetCurrentContext()->ErrorCallback = [](ImGuiContext *, void *data, const char *message) {
			static_cast<std::string *>(data)->append(message).append("\n");
		};
	}

	cyui::Config ui_config;
	ui_config.themeKey = "navy";
	ui_config.density = cyui::Density::compact;
	ui_config.dpiScale = ImGui_ImplWin32_GetDpiScaleForHwnd(window);
	ui_config.squareWindows = true;
	cyui::apply(ui_config);
	cyui::loadFonts();

	ImGui_ImplWin32_Init(window);
	ImGui_ImplDX11_Init(g_device, g_context);

	// Created here and released after the application is gone, which only draws it.
	ID3D11ShaderResourceView *logo = nullptr;
	int ui_capture_errors = 0;
	{
		cygi::Application application(g_device, g_context);
        g_application = &application;
        application.SetInstaller(&installer);
		application.SetAdapterName(g_adapter_name);
		logo = LoadLogo(instance, g_device);
		application.SetLogo(logo);
		std::string capture_theme = cyui::currentThemeKey();
		int capture_density = cyui::density() == cyui::Density::comfortable ? 1 : 0;
		float capture_scale = cyui::dpi() / ImGui_ImplWin32_GetDpiScaleForHwnd(window);

		// --connect[=<pid>] attaches to a running session at start-up, and --level=<name> sets the
		// tracking level on it, so a demo launcher or a script does not need someone to click.
		// Without them nothing is connected and nothing is changed, as before.
		if (int count = 0; LPWSTR *arguments = CommandLineToArgvW(GetCommandLineW(), &count))
		{
			bool connected = false;
			std::string help_topic, help_language;
			bool help_requested = false;
			for (int i = 1; i < count; ++i)
			{
				const std::wstring argument = arguments[i];
                if (argument == L"--updates") { installer.RequestWindow(); continue; }
                if (argument == L"--check-updates") { installer.Check(); continue; }
                if (argument == L"--cy-updated-from" && i + 1 < count) {
                    const auto from = cymcp::path_utf8(std::filesystem::path(arguments[++i]));
                    application.SetUpdatedFrom(from);
                    cyui::notify(("Updated from " + from).c_str(), cyui::Tone::success);
                    continue;
                }
                if(argument==L"--mcp-permission=read-only")application.SetMcpPermission(cygi::McpPermission::read_only);
                else if(argument==L"--mcp-permission=debug-control")application.SetMcpPermission(cygi::McpPermission::debug_control);
                else if(argument==L"--mcp-permission=shader-modification")application.SetMcpPermission(cygi::McpPermission::shader_modification);
				if (argument.rfind(L"--help-topic=", 0) == 0)
				{
					help_topic = std::filesystem::path(argument.substr(13)).string(); help_requested = true;
					continue;
				}
				if (argument.rfind(L"--help-language=", 0) == 0)
				{
					help_language = std::filesystem::path(argument.substr(16)).string(); help_requested = true;
					continue;
				}
				if (argument.rfind(L"--help-url-file=", 0) == 0)
				{
					application.SetHelpUrlOutput(std::filesystem::path(argument.substr(16)));
					continue;
				}
				if (!ui_capture.empty() && argument.rfind(L"--ui-theme=", 0) == 0)
				{
					capture_theme = std::filesystem::path(argument.substr(11)).string();
					continue;
				}
				if (!ui_capture.empty() && argument == L"--ui-comfortable")
				{
					capture_density = 1;
					continue;
				}
				if (!ui_capture.empty() && argument.rfind(L"--ui-scale=", 0) == 0)
				{
					capture_scale = std::wcstof(argument.c_str() + 11, nullptr);
					continue;
				}
				if (!ui_capture.empty() && argument.rfind(L"--ui-size=", 0) == 0)
				{
					unsigned int width = 0, height = 0;
					if (std::swscanf(argument.c_str() + 10, L"%ux%u", &width, &height) == 2 &&
						width >= 640 && height >= 480 && width <= 3840 && height <= 2160)
					{
						RECT rect = { 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
						AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
						SetWindowPos(window, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
							SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
					}
					continue;
				}
				if (!connected && argument.rfind(L"--connect", 0) == 0)
				{
					uint32_t process_id = 0;
					if (const size_t equals = argument.find(L'='); equals != std::wstring::npos)
						process_id = static_cast<uint32_t>(
							std::wcstoul(argument.c_str() + equals + 1, nullptr, 10));

					std::string message;
					application.ConnectToFirstSession(process_id, message);
					connected = true;
					continue;
				}

				// Deliberately after --connect in the same pass: setting a level means nothing
				// until there is a session to set it on, and the order on the line is the order
				// a person would expect.
				if (argument.rfind(L"--level=", 0) == 0)
				{
					const std::wstring name = argument.substr(8);
					const cygi::TrackingLevel level =
						name == L"idle" ? cygi::TrackingLevel::idle :
						name == L"tracking" ? cygi::TrackingLevel::tracking :
						name == L"pass-timing" ? cygi::TrackingLevel::pass_timing :
						name == L"capture" ? cygi::TrackingLevel::capture :
						name == L"full-draw-timing" ? cygi::TrackingLevel::full_draw_timing :
						cygi::TrackingLevel::tracking;

					std::string message;
					application.SetTrackingLevel(level, message);
					continue;
				}

				// --select-shader=<id> [--decompile] [--time] --show=<view>[,<view>]: open straight on a view,
				// for a script or a screenshot, without moving anyone's cursor.
				if (argument.rfind(L"--select-shader=", 0) == 0)
				{
					const uint32_t shader_id = static_cast<uint32_t>(std::wcstoul(argument.c_str() + 16, nullptr, 10));
					bool decompile = false;
					bool time = false;
					for (int j = 1; j < count; ++j)
					{
						decompile = decompile || std::wstring(arguments[j]) == L"--decompile";
						time = time || std::wstring(arguments[j]) == L"--time";
					}
					application.RequestStartupShader(shader_id, decompile, time);
					continue;
				}
				if (argument.rfind(L"--search=", 0) == 0)
				{
					std::string query;
					for (size_t k = 9; k < argument.size(); ++k)
						query += static_cast<char>(argument[k]);
					application.SetShaderSearch(query);
					continue;
				}
				if (argument.rfind(L"--show=", 0) == 0)
				{
					std::wstring views = argument.substr(7);
					size_t start = 0;
					while (start <= views.size())
					{
						size_t end = views.find(L',', start);
						if (end == std::wstring::npos)
							end = views.size();
						// The view names are ASCII.
						std::string view;
						for (size_t k = start; k < end; ++k)
							view += static_cast<char>(views[k]);
						application.RequestStartupView(view);
						start = end + 1;
					}
				}
			}
			if (help_requested) application.OpenHelp(help_topic.empty() ? "welcome" : help_topic, help_language);
			LocalFree(arguments);
		}
		if (!ui_capture.empty())
			application.SetAppearance(capture_theme, capture_density, capture_scale, false);

		auto previous = std::chrono::steady_clock::now();
        application.StartMcp();
		const auto capture_start = previous;
		int rendered_frames = 0;
		bool running = true;
        bool healthy = false, rollback_close_requested = false;
		while (running)
		{
            installer.Tick(healthy);
            if (auto notice = installer.TakeNotice(); !notice.empty()) cyui::notify(notice.c_str(), cyui::Tone::info);
            if (installer.ExitRequested() && !rollback_close_requested) {
                rollback_close_requested = true;
                PostMessageW(window, WM_CLOSE, 0, 0);
            }
			MSG message;
			while (PeekMessage(&message, nullptr, 0U, 0U, PM_REMOVE))
			{
				TranslateMessage(&message);
				DispatchMessage(&message);
				if (message.message == WM_QUIT)
					running = false;
			}
			if (!running)
				break;

			// Do not burn a core while the window is hidden or occluded.
			if (ui_capture.empty() && g_swapchain_occluded && g_swapchain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
			{
				Sleep(10);
				continue;
			}
			g_swapchain_occluded = false;

			if (g_resize_width != 0 && g_resize_height != 0)
			{
				CleanupRenderTarget();
				g_swapchain->ResizeBuffers(0, g_resize_width, g_resize_height, DXGI_FORMAT_UNKNOWN, 0);
				g_resize_width = 0;
				g_resize_height = 0;
				CreateRenderTarget();
			}

			const auto now = std::chrono::steady_clock::now();
			const double delta = std::chrono::duration<double>(now - previous).count();
			previous = now;

			application.UpdateDisplayDpi(ImGui_ImplWin32_GetDpiScaleForHwnd(window));
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();

			application.Draw(delta);
			cyui::renderNotifications();
			if (application.WantsExit())
				running = false;

			ImGui::Render();
			if (!ui_capture.empty())
				ui_capture_errors += ImGui::GetCurrentContext()->ErrorCountCurrentFrame;
			const ImVec4 ground = cyui::vec(cyui::palette().bg0);
			const float kClearColor[4] = { ground.x, ground.y, ground.z, ground.w };
			g_context->OMSetRenderTargets(1, &g_render_target, nullptr);
			g_context->ClearRenderTargetView(g_render_target, kClearColor);
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			if (!ui_capture.empty() && ++rendered_frames >= 60 &&
				std::chrono::duration<double>(now - capture_start).count() >= 2.0)
			{
				if (!SaveUiCapture(ui_capture))
					++ui_capture_errors;
				running = false;
			}

			if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
			{
				ImGui::UpdatePlatformWindows();
				ImGui::RenderPlatformWindowsDefault();
			}

			const HRESULT present = g_swapchain->Present(1, 0);
            healthy = healthy || present == S_OK;
			g_swapchain_occluded = present == DXGI_STATUS_OCCLUDED;
		}
	}

	g_application = nullptr;
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	if (logo != nullptr)
		logo->Release();
	CleanupDeviceD3D();
	DestroyWindow(window);
	UnregisterClassW(window_class.lpszClassName, instance);
	if (!ui_capture.empty() && !ui_diagnostics.empty())
	{
		std::ofstream log(std::filesystem::path(ui_capture.wstring() + L".errors.txt"));
		log << ui_diagnostics;
	}
	return ui_capture_errors == 0 ? 0 : 2;
}
