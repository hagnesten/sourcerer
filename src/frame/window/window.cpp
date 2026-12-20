#include "frame/window/window.h"
#include "optics/gpu/gpu.h"
#include "staple/clock/clock.h"
#include "staple/utility/utility.h"
#include "machine/desktop/desktop.h"
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>

frame::window_state frame::desk;

float frame::window_scale ( ) {

	UINT dots = desk.handle ? GetDpiForWindow ( desk.handle ) : GetDpiForSystem ( );

	return static_cast < float > ( dots ? dots : 96 ) / 96.0f;

}

bool frame::open_window ( ) {

	HINSTANCE instance = GetModuleHandleW ( nullptr );
	WNDCLASSEXW type = { };

	SetProcessDpiAwarenessContext ( DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 );
	type.cbSize = sizeof ( type );
	type.lpfnWndProc = reinterpret_cast < WNDPROC > ( &window_procedure );
	type.hInstance = instance;
	type.hCursor = LoadCursorW ( nullptr, IDC_ARROW );
	type.hIcon = LoadIconW ( instance, MAKEINTRESOURCEW ( 1 ) );
	type.hIconSm = static_cast < HICON > ( LoadImageW ( instance, MAKEINTRESOURCEW ( 1 ), IMAGE_ICON, GetSystemMetrics ( SM_CXSMICON ), GetSystemMetrics ( SM_CYSMICON ), 0 ) );
	type.lpszClassName = L"sourcerer";
	type.style = CS_DBLCLKS;

	if ( !RegisterClassExW ( &type ) )
		return false;

	float scale = static_cast < float > ( GetDpiForSystem ( ) ) / 96.0f;
	int32_t wide = static_cast < int32_t > ( 1360.0f * scale );
	int32_t tall = static_cast < int32_t > ( 860.0f * scale );
	RECT work = { };

	SystemParametersInfoW ( SPI_GETWORKAREA, 0, &work, 0 );
	wide = staple::min ( wide, static_cast < int32_t > ( work.right - work.left ) - 40 );
	tall = staple::min ( tall, static_cast < int32_t > ( work.bottom - work.top ) - 40 );

	int32_t x = work.left + ( work.right - work.left - wide ) / 2;
	int32_t y = work.top + ( work.bottom - work.top - tall ) / 2;

	desk.handle = CreateWindowExW ( 0, L"sourcerer", L"Sourcerer", WS_OVERLAPPEDWINDOW, x, y, wide, tall, nullptr, nullptr, instance, nullptr );

	if ( !desk.handle )
		return false;

	MARGINS margins = { 0, 0, 1, 0 };

	DwmExtendFrameIntoClientArea ( desk.handle, &margins );

	BOOL dark = desk.app && !desk.app->light ? TRUE : FALSE;

	DwmSetWindowAttribute ( desk.handle, 20, &dark, sizeof ( dark ) );
	DragAcceptFiles ( desk.handle, TRUE );
	desk.app->window = desk.handle;
	SetWindowPos ( desk.handle, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER );

	RECT client = { };

	GetClientRect ( desk.handle, &client );

	if ( !desk.device->attach ( desk.target, desk.handle, client.right, client.bottom ) )
		return false;

	desk.app->resize ( client.right, client.bottom, window_scale ( ) );
	ShowWindow ( desk.handle, SW_SHOWNORMAL );

	return true;

}

void frame::sync_size ( ) {

	RECT client = { };

	GetClientRect ( desk.handle, &client );

	if ( client.right <= 0 || client.bottom <= 0 )
		return;

	desk.app->maximized = IsZoomed ( desk.handle ) != FALSE;
	desk.device->resize ( desk.target, client.right, client.bottom );
	desk.app->resize ( client.right, client.bottom, window_scale ( ) );

}

void frame::recover_device ( ) {

	desk.device->release ( desk.target );
	desk.device->shutdown ( );

	if ( !desk.device->setup ( ) )
		return;

	RECT client = { };

	GetClientRect ( desk.handle, &client );
	desk.device->attach ( desk.target, desk.handle, client.right, client.bottom );
	desk.app->lost_device ( );

}

void frame::present_frame ( ) {

	if ( desk.minimized )
		return;

	desk.app->frame ( staple::seconds ( ) );
	desk.device->present ( desk.target, desk.device->chrome );

	if ( !desk.device->healthy ( ) )
		recover_device ( );

	update_cursor ( );
	apply_wish ( desk.app->take_wish ( ) );

}

void frame::apply_wish ( wish value ) {

	switch ( value ) {

		case wish::MINIMIZE:
			ShowWindow ( desk.handle, SW_MINIMIZE );
			break;

		case wish::MAXIMIZE:
			ShowWindow ( desk.handle, IsZoomed ( desk.handle ) ? SW_RESTORE : SW_MAXIMIZE );
			break;

		case wish::CLOSE:
			PostMessageW ( desk.handle, WM_CLOSE, 0, 0 );
			break;

		case wish::FULLSCREEN:
		case wish::WINDOWED:
			set_fullscreen ( value == wish::FULLSCREEN );
			break;

		case wish::OPEN_FILE:
		case wish::PICK_FILE:
		case wish::PICK_FOLDER:
			pick_file ( value );
			break;

		default:
			break;

	}

}

void frame::set_fullscreen ( bool wanted ) {

	if ( wanted == desk.app->fullscreen )
		return;

	if ( wanted ) {

		WINDOWPLACEMENT place = { };
		MONITORINFO screen = { };

		place.length = sizeof ( place );
		GetWindowPlacement ( desk.handle, &place );
		desk.saved_zoomed = IsZoomed ( desk.handle ) != 0;
		desk.saved_style = GetWindowLongPtrW ( desk.handle, GWL_STYLE ) & ~static_cast < LONG_PTR > ( WS_MAXIMIZE | WS_MINIMIZE );
		desk.saved_rect [ 0 ] = place.rcNormalPosition.left;
		desk.saved_rect [ 1 ] = place.rcNormalPosition.top;
		desk.saved_rect [ 2 ] = place.rcNormalPosition.right;
		desk.saved_rect [ 3 ] = place.rcNormalPosition.bottom;
		screen.cbSize = sizeof ( screen );
		GetMonitorInfoW ( MonitorFromWindow ( desk.handle, MONITOR_DEFAULTTONEAREST ), &screen );
		SetWindowLongPtrW ( desk.handle, GWL_STYLE, WS_POPUP | WS_VISIBLE );
		SetWindowPos ( desk.handle, HWND_TOP, screen.rcMonitor.left, screen.rcMonitor.top, screen.rcMonitor.right - screen.rcMonitor.left, screen.rcMonitor.bottom - screen.rcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW );

	} else {

		WINDOWPLACEMENT place = { };

		desk.app->fullscreen = false;
		place.length = sizeof ( place );
		place.showCmd = desk.saved_zoomed ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
		place.rcNormalPosition = { desk.saved_rect [ 0 ], desk.saved_rect [ 1 ], desk.saved_rect [ 2 ], desk.saved_rect [ 3 ] };
		SetWindowLongPtrW ( desk.handle, GWL_STYLE, static_cast < LONG_PTR > ( desk.saved_style ) );
		SetWindowPlacement ( desk.handle, &place );
		SetWindowPos ( desk.handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW );

	}

	desk.app->fullscreen = wanted;
	sync_size ( );

}

void frame::pick_file ( wish kind ) {

	IFileOpenDialog* dialog = nullptr;

	if ( FAILED ( CoCreateInstance ( CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS ( &dialog ) ) ) )
		return;

	wchar_t parts [ 1024 ] = { };
	const wchar_t* pieces [ 16 ] = { };
	COMDLG_FILTERSPEC kinds [ 8 ] = { };
	int32_t piece_count = 0;
	uint32_t kind_count = 0;
	int32_t used = 0;
	const wchar_t* source = desk.app->file_filter.get ( );

	pieces [ piece_count++ ] = parts;

	for ( int32_t i = 0; source [ i ] && used < 1022; i++ ) {

		if ( source [ i ] == L'\x0001' ) {

			parts [ used++ ] = 0;

			if ( piece_count < 16 )
				pieces [ piece_count++ ] = parts + used;

		} else
			parts [ used++ ] = source [ i ];

	}

	for ( int32_t i = 0; i + 1 < piece_count && kind_count < 8; i += 2 )
		kinds [ kind_count++ ] = { pieces [ i ], pieces [ i + 1 ] };

	if ( !kind_count )
		kinds [ kind_count++ ] = { L"All files", L"*.*" };

	IShellItem* picked = nullptr;

	if ( kind == wish::PICK_FOLDER ) {

		FILEOPENDIALOGOPTIONS options = 0;

		dialog->GetOptions ( &options );
		dialog->SetOptions ( options | FOS_PICKFOLDERS );
		dialog->SetTitle ( L"Choose a folder" );

	} else {

		dialog->SetFileTypes ( kind_count, kinds );
		dialog->SetTitle ( kind == wish::OPEN_FILE ? L"Open an archive" : L"Choose a file" );

	}

	if ( SUCCEEDED ( dialog->Show ( desk.handle ) ) && SUCCEEDED ( dialog->GetResult ( &picked ) ) ) {

		wchar_t* path = nullptr;

		if ( SUCCEEDED ( picked->GetDisplayName ( SIGDN_FILESYSPATH, &path ) ) ) {

			if ( kind == wish::OPEN_FILE )
				desk.app->file_picked ( path );
			else
				desk.app->path_picked ( path );

			CoTaskMemFree ( path );

		}

		picked->Release ( );

	}

	dialog->Release ( );

}

void frame::update_cursor ( ) {

	POINT at = { };

	GetCursorPos ( &at );

	if ( WindowFromPoint ( at ) != desk.handle )
		return;

	ScreenToClient ( desk.handle, &at );

	RECT client = { };

	GetClientRect ( desk.handle, &client );

	if ( at.x < 0 || at.y < 0 || at.x >= client.right || at.y >= client.bottom || edge_hit ( at.x, at.y ) != HTCLIENT )
		return;

	const wchar_t* shape = IDC_ARROW;

	switch ( desk.app->wanted_cursor ) {

		case link::pointer::TEXT:
			shape = IDC_IBEAM;
			break;

		case link::pointer::HAND:
			shape = IDC_HAND;
			break;

		case link::pointer::SIZE_WE:
			shape = IDC_SIZEWE;
			break;

		case link::pointer::SIZE_NS:
			shape = IDC_SIZENS;
			break;

		default:
			break;

	}

	SetCursor ( LoadCursorW ( nullptr, shape ) );

}

int64_t frame::edge_hit ( int32_t x, int32_t y ) {

	if ( IsZoomed ( desk.handle ) || desk.app->fullscreen )
		return HTCLIENT;

	RECT client = { };

	GetClientRect ( desk.handle, &client );

	int32_t band = static_cast < int32_t > ( 6.0f * window_scale ( ) );
	bool left = x < band;
	bool right = x >= client.right - band;
	bool top = y < band;
	bool bottom = y >= client.bottom - band;

	if ( top && left )
		return HTTOPLEFT;

	if ( top && right )
		return HTTOPRIGHT;

	if ( bottom && left )
		return HTBOTTOMLEFT;

	if ( bottom && right )
		return HTBOTTOMRIGHT;

	if ( top )
		return HTTOP;

	if ( bottom )
		return HTBOTTOM;

	if ( left )
		return HTLEFT;

	if ( right )
		return HTRIGHT;

	return HTCLIENT;

}

int64_t __stdcall frame::window_procedure ( HWND__* handle, uint32_t message, uint64_t wide, int64_t narrow ) {

	studio* app = desk.app;

	if ( !app || !desk.handle )
		return DefWindowProcW ( handle, message, wide, narrow );

	float scale = window_scale ( );
	auto logical = [ & ] ( int64_t value ) {

		return math::vec2 ( static_cast < float > ( GET_X_LPARAM ( value ) ) / scale, static_cast < float > ( GET_Y_LPARAM ( value ) ) / scale );

	};
	auto keyboard = [ & ] ( ) {

		app->modifiers ( GetKeyState ( VK_SHIFT ) < 0, GetKeyState ( VK_CONTROL ) < 0, GetKeyState ( VK_MENU ) < 0 );

	};

	switch ( message ) {

		case WM_NCCALCSIZE:

			if ( wide ) {

				if ( IsZoomed ( handle ) && !app->fullscreen ) {

					NCCALCSIZE_PARAMS* sizes = reinterpret_cast < NCCALCSIZE_PARAMS* > ( narrow );
					UINT dots = GetDpiForWindow ( handle );
					int32_t edge = GetSystemMetricsForDpi ( SM_CXFRAME, dots ) + GetSystemMetricsForDpi ( SM_CXPADDEDBORDER, dots );

					sizes->rgrc [ 0 ].left += edge;
					sizes->rgrc [ 0 ].right -= edge;
					sizes->rgrc [ 0 ].top += edge;
					sizes->rgrc [ 0 ].bottom -= edge;

				}

				return 0;

			}

			break;

		case WM_NCHITTEST: {

			POINT at = { GET_X_LPARAM ( narrow ), GET_Y_LPARAM ( narrow ) };

			ScreenToClient ( handle, &at );

			int64_t edge = edge_hit ( at.x, at.y );

			if ( edge != HTCLIENT )
				return edge;

			zone found = app->hit_test ( math::vec2 ( static_cast < float > ( at.x ) / scale, static_cast < float > ( at.y ) / scale ) );

			return found == zone::CAPTION ? HTCAPTION : HTCLIENT;

		}

		case WM_SIZE:
			desk.minimized = wide == SIZE_MINIMIZED;

			if ( !desk.minimized ) {

				sync_size ( );
				present_frame ( );

			}

			return 0;

		case WM_DPICHANGED: {

			RECT* suggested = reinterpret_cast < RECT* > ( narrow );

			SetWindowPos ( handle, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE );
			sync_size ( );

			return 0;

		}

		case WM_GETMINMAXINFO: {

			MINMAXINFO* limits = reinterpret_cast < MINMAXINFO* > ( narrow );

			limits->ptMinTrackSize.x = static_cast < LONG > ( 760.0f * scale );
			limits->ptMinTrackSize.y = static_cast < LONG > ( 480.0f * scale );

			return 0;

		}

		case WM_MOUSEMOVE:

			if ( !desk.tracking ) {

				TRACKMOUSEEVENT track = { sizeof ( track ), TME_LEAVE, handle, 0 };

				TrackMouseEvent ( &track );
				desk.tracking = true;

			}

			app->mouse_move ( logical ( narrow ) );

			return 0;

		case WM_MOUSELEAVE:
			desk.tracking = false;

			if ( !app->mouse_down )
				app->mouse_leave ( );

			return 0;

		case WM_LBUTTONDOWN:
			SetCapture ( handle );
			keyboard ( );
			app->mouse_move ( logical ( narrow ) );
			app->mouse_button ( true );
			return 0;

		case WM_LBUTTONDBLCLK:
			SetCapture ( handle );
			keyboard ( );
			app->mouse_move ( logical ( narrow ) );
			app->mouse_double ( );
			return 0;

		case WM_LBUTTONUP:
			ReleaseCapture ( );
			app->mouse_move ( logical ( narrow ) );
			app->mouse_button ( false );
			return 0;

		case WM_RBUTTONDOWN:
		case WM_MBUTTONDOWN:
			app->pending = staple::max ( app->pending, 2 );
			return 0;

		case WM_MOUSEWHEEL:
			keyboard ( );
			app->wheel ( static_cast < float > ( GET_WHEEL_DELTA_WPARAM ( wide ) ) / static_cast < float > ( WHEEL_DELTA ) );
			return 0;

		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
			keyboard ( );
			machine::note_key ( static_cast < uint32_t > ( wide ), true );
			app->key_down ( static_cast < uint32_t > ( wide ) );

			if ( message == WM_SYSKEYDOWN && wide != VK_F4 )
				return 0;

			break;

		case WM_KEYUP:
		case WM_SYSKEYUP:
			keyboard ( );
			machine::note_key ( static_cast < uint32_t > ( wide ), false );
			app->key_up ( static_cast < uint32_t > ( wide ) );
			break;

		case WM_CHAR:
			app->typed_char ( static_cast < wchar_t > ( wide ) );
			return 0;

		case WM_KILLFOCUS:
			app->focus_lost ( );
			return 0;

		case WM_SETCURSOR:

			if ( LOWORD ( narrow ) == HTCLIENT ) {

				update_cursor ( );

				return TRUE;

			}

			break;

		case WM_DROPFILES: {

			HDROP dropped = reinterpret_cast < HDROP > ( wide );
			wchar_t path [ 1024 ] = { };

			if ( DragQueryFileW ( dropped, 0, path, 1023 ) )
				app->open_path ( path );

			DragFinish ( dropped );

			return 0;

		}

		case WM_ERASEBKGND:
			return 1;

		case WM_PAINT: {

			PAINTSTRUCT paint = { };

			BeginPaint ( handle, &paint );
			EndPaint ( handle, &paint );
			present_frame ( );

			return 0;

		}

		case WM_CLOSE:
			DestroyWindow ( handle );
			return 0;

		case WM_DESTROY:
			PostQuitMessage ( 0 );
			return 0;

		default:
			break;

	}

	return DefWindowProcW ( handle, message, wide, narrow );

}

int32_t frame::run_loop ( ) {

	MSG message = { };

	for ( ;; ) {

		while ( PeekMessageW ( &message, nullptr, 0, 0, PM_REMOVE ) ) {

			if ( message.message == WM_QUIT )
				return static_cast < int32_t > ( message.wParam );

			TranslateMessage ( &message );
			DispatchMessageW ( &message );

		}

		double now = staple::seconds ( );
		double wake = desk.app->next_wake ( now );

		if ( !desk.minimized && ( desk.app->needs_frame ( ) || ( wake >= 0.0 && wake <= now ) ) ) {

			present_frame ( );
			DwmFlush ( );

			continue;

		}

		DWORD wait = INFINITE;

		if ( wake >= 0.0 )
			wait = static_cast < DWORD > ( staple::clamp ( ( wake - now ) * 1000.0, 1.0, 1000.0 ) );

		MsgWaitForMultipleObjectsEx ( 0, nullptr, wait, QS_ALLINPUT, MWMO_INPUTAVAILABLE );

	}

}