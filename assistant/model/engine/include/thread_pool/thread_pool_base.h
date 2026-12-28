#ifndef THREAD_POOL_BASE_H
#define THREAD_POOL_BASE_H

#include <functional>
#include <memory>
#include <future>
#include <atomic>
#include <type_traits>

 





class ThreadPoolBase {
public:
     


    virtual ~ThreadPoolBase() = default;

     








    template<class F, class... Args>
    auto submit(F&& f, Args&&... args) 
        -> std::future<std::invoke_result_t<F, Args...>> {
        return submit_impl(std::forward<F>(f), std::forward<Args>(args)...);
    }

     





    template<class F>
    void post(F&& f) {
        post_impl(std::forward<F>(f));
    }

     


    virtual void start() = 0;

     




    virtual void stop(bool wait_for_tasks = true) = 0;

     




    virtual size_t thread_count() const = 0;
    virtual bool is_running() const = 0;

protected:
     








    template<class F, class... Args>
    auto submit_impl(F&& f, Args&&... args) 
          -> std::future<std::invoke_result_t<F, Args...>>;

     





    virtual void post_impl(std::function<void()> f) = 0;
};

#endif  