#include "Basic/Application/Application.hpp"

#include "Debug/Log.hpp"
#include "Debug/Profiler.hpp"
#include "input/input.h"
#include "OS/OS.hpp"



namespace Basic
{

static void _default_event_handler(Core::Opaque* user_data, const Event& e)
{
    Application* app = user_data->cast<Application*>();
    app->handle_event(e);
}

Application::Application(const ApplicationAllocateInfo& alloc_info)
: data(alloc_info.allocator), window(alloc_info.allocator, Core::Opaque::from(*this), &_default_event_handler)
{
    data.program_start = OS::get_time();
    data.last_time = OS::get_time();
    data.can_tick = true;
}

Application::~Application()
{}

void Application::initialize(const ApplicationInitializeInfo&)
{
}

void Application::shutdown()
{
}

void Application::update(f32)
{
}

void Application::render()
{
}

void Application::event(const Event&) {}

void Application::handle_event(const Event& e)
{
    if (e.type == EventType::WindowClose)
    {
        const InputEventWindowClose& close_event = e.get<InputEventWindowClose>();
        if (&close_event.window == &window)
        {
            data.can_tick = false;
            data.window_closed = true;
        }
    }
    
    if (data.can_tick)
    {
        event(e);
    }
}

void Application::pre_tick()
{
    Input::update();
}

void Application::tick()
{
    if (!data.can_tick)
    {
        return;
    }

    f32 current = OS::get_time() - data.program_start;
    data.delta_time = current - data.last_time;
    data.last_time = current;

    data.time_accum += data.delta_time;
    if (data.time_accum >= 1.0)
    {
        data.fps_counter = data.fps_accum;
        data.fps = data.fps_counter;
        Log::info(
            "Frame Info: FPS: {}\n"
            "\tAvg Frame Time: {}\n"
            "\tUpdate Time: {}\n"
            "\tRender Time: {}",
            data.fps_counter, data.delta_time,
            data.debug_time.update_time, 
            data.debug_time.render_time
        );

        data.fps_accum = 0;
        data.time_accum = 0;
    }

    {
        PROFILE_SCOPE(
            data.debug_time.update_time = duration;
        );

        update(data.delta_time);
    }

    {
        PROFILE_SCOPE(
            data.debug_time.render_time = duration;
        );

        render();
        data.fps_accum++;
    }

    data.main_queue.run();
}

void Application::run()
{
    initialize({.allocator = data.allocator});

    while (!data.window_closed)
    {
        pre_tick();
        window.poll();

        if (data.can_tick)
        {
            tick();
        }
    }

    shutdown();
}

}
