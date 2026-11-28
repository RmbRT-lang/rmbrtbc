// Helper code starts here

// Some standard includes.
#define __RL_FULL_FEATURES
#include <bit>
#ifdef __RL_FULL_FEATURES
//#include <new>
//#include <coroutine>
#include <exception>
#include <future>
#include <thread>
#include <random>
#include <unistd.h>
#undef EOF
#else
using nullptr_t = decltype(nullptr);
typedef unsigned char uint8_t;
typedef signed char int8_t;
typedef unsigned short uint16_t;
typedef signed short int16_t;
typedef unsigned uint32_t;
typedef int int32_t;
typedef unsigned long uint64_t;
typedef long int64_t;
typedef uint64_t uintptr_t, size_t;
typedef int64_t intptr_t, ssize_t;

static_assert(sizeof(uint8_t) == 1);
static_assert(sizeof(uint16_t) == 2);
static_assert(sizeof(uint32_t) == 4);
static_assert(sizeof(uint64_t) == 8);
static_assert(sizeof(uintptr_t) == sizeof(void *));

namespace std {
	using ::uint8_t;
	using ::int8_t;
	using ::uint16_t;
	using ::int16_t;
	using ::uint32_t;
	using ::int32_t;
	using ::uint64_t;
	using ::int64_t;
	using ::intptr_t;
	using ::uintptr_t;
}

extern "C" int printf(char const *, ...);
#endif

#include <type_traits>
#include <tuple>

// Enforce inlining of helper functions etc. even on -O0.
#define inline [[gnu::always_inline]]

#ifdef __RL_FULL_FEATURES

static unsigned const __rl_thread_count = std::thread::hardware_concurrency();
#define THREAD_COUNT __rl_thread_count

// Enable the use of std::future<T> as a coroutine type
// by using a std::promise<T> as the promise type.
/*template <typename T, typename... Args>
requires(!std::is_void_v<T> && !std::is_reference_v<T>)
struct std::coroutine_traits<std::future<T>, Args...> {
	struct promise_type : std::promise<T> {
		std::future<T> get_return_object() noexcept {
			return this->get_future();
		}

		std::suspend_never initial_suspend() const noexcept { return {}; }
		std::suspend_never final_suspend() const noexcept { return {}; }

		void return_value(const T &value)
		noexcept(std::is_nothrow_copy_constructible_v<T>) {
			this->set_value(value);
		}
		void return_value(T &&value)
		noexcept(std::is_nothrow_move_constructible_v<T>) {
			this->set_value(std::move(value));
		}
		void unhandled_exception() noexcept {
			this->set_exception(std::current_exception());
		}
	};
};

// Same for std::future<void>.
template <typename... Args>
struct std::coroutine_traits<std::future<void>, Args...> {
	struct promise_type : std::promise<void> {
		std::future<void> get_return_object() noexcept {
			return this->get_future();
		}

		std::suspend_never initial_suspend() const noexcept { return {}; }
		std::suspend_never final_suspend() const noexcept { return {}; }

		void return_void() noexcept {
			this->set_value();
		}
		void unhandled_exception() noexcept {
			this->set_exception(std::current_exception());
		}
	};
};

// Allow co_await'ing std::future<T> and std::future<void>
// by naively spawning a new thread for each co_await.
template <typename T>
auto operator co_await(std::future<T> &&future) noexcept
	requires(!std::is_reference_v<T>) {
	struct awaiter : std::future<T> {
		bool await_ready() const noexcept {
			using namespace std::chrono_literals;
			return this->wait_for(0s) != std::future_status::timeout;
		}
		void await_suspend(std::coroutine_handle<> cont) const {
			std::thread([this, cont] {
			this->wait();
			cont();
			}).detach();
		}
		T await_resume() { return this->get(); }
	};
	return awaiter{std::move(future)};
}

template<class T>
auto operator co_await(std::future<T> &future) noexcept {
	return operator co_await(std::move(future));
}
*/
#endif

// Helpers for implementing language features.
namespace __rl
{
	template<class Ret, class ...Args>
	using function_t = Ret(Args...);

	template<class T>
	class Deferrer
	{
		T m_fn;
	public:
		inline constexpr Deferrer(T const& fn):
			m_fn(fn)
		{
		}
		inline constexpr ~Deferrer()
		{
			m_fn();
		}
	};

#ifdef __RL_FULL_FEATURES

	inline constexpr void sleep_thread() { std::this_thread::yield(); }
	inline constexpr void sleep_thread(uint64_t nanos) {
		std::this_thread::sleep_for(std::chrono::nanoseconds(nanos));
	}
/*
	inline constexpr auto sleep_coroutine() {
		struct yielder {
			bool await_ready() { return false; }
			void await_suspend(std::coroutine_handle<> cont) const {
				std::thread([cont] {
					cont();
				}).detach();
			}
			void await_resume() {}
		};
		return yielder{};
	}

	inline constexpr auto sleep_coroutine(int64_t nanos) {
		struct sleeper {
			int64_t m_nanos;
			sleeper(int64_t nanos): m_nanos(nanos)
			{}

			bool await_ready() { return m_nanos <= 0; }
			void await_suspend(std::coroutine_handle<> cont) const {
				std::thread([this, cont] {
					std::this_thread::sleep_for(std::chrono::nanoseconds(m_nanos));
					cont();
				}).detach();
			}
			void await_resume() {}
		};

		return sleeper{nanos};
	}
*/
	struct timeout_throw_t{};

	struct default_init_t
	{
		constexpr operator bool() const { return false; }
		constexpr operator char() const { return 0; }
		constexpr operator float() const { return 0; }
		constexpr operator double() const { return 0; }
		constexpr operator uint8_t() const { return 0; }
		constexpr operator uint16_t() const { return 0; }
		constexpr operator uint32_t() const { return 0; }
		constexpr operator uint64_t() const { return 0; }
		constexpr operator int8_t() const { return 0; }
		constexpr operator int16_t() const { return 0; }
		constexpr operator int32_t() const { return 0; }
		constexpr operator int64_t() const { return 0; }
		template<class T> constexpr operator T*() const { return nullptr; }
	} const default_init;


	struct bare_init_t
	{
		constexpr operator bool() const { bool v; return v; }
		constexpr operator char() const { char v; return v; }
		constexpr operator float() const { float v; return v; }
		constexpr operator double() const { double v; return v; }
		constexpr operator uint8_t() const { uint8_t v; return v; }
		constexpr operator uint16_t() const { uint16_t v; return v; }
		constexpr operator uint32_t() const { uint32_t v; return v; }
		constexpr operator uint64_t() const { uint64_t v; return v; }
		constexpr operator int8_t() const { int8_t v; return v; }
		constexpr operator int16_t() const { int16_t v; return v; }
		constexpr operator int32_t() const { int32_t v; return v; }
		constexpr operator int64_t() const { int64_t v; return v; }
		template<class T> constexpr operator T*() const { T * v; return v; }
	} const bare_init;

	template<class Result>
	class ProcessHandle : std::future<Result>
	{
		std::mutex m;
		Result * m_result;

		Result & get_result()
		{
			if(!m_result)
			{
				if(!this->valid())
					throw std::runtime_error("invalid process handle.");
				m_result = new Result(this->get());
			}
			return *m_result;
		}
	public:
		ProcessHandle()
			{}
		ProcessHandle(default_init_t)
			{}
		ProcessHandle(bare_init_t)
			{}
		ProcessHandle(std::future<Result> &&f):
			std::future<Result>(std::move(f)),
			m_result(nullptr)
		{
			if(!this->valid())
				throw std::runtime_error("invalid process handle.");
		}
		ProcessHandle(ProcessHandle&& move):
			m_result(nullptr)
		{
			*this = std::move(move);
		}
		~ProcessHandle() { if(m_result) delete m_result; }

		ProcessHandle<Result> &operator=(ProcessHandle<Result> &&mv)
		{
			if(this == &mv)
				return *this;
			std::lock_guard l2{m};
			if(this->valid())
				throw std::runtime_error("cannot assign to non-empty process handle");
			std::lock_guard l{mv.m};

			if(this->m_result)
				delete(this->m_result);
			this->m_result = mv.m_result;
			static_cast<std::future<Result> &>(*this) = std::move(mv);
			mv.m_result = nullptr;
			return *this;
		}

		inline constexpr operator bool() const
		{
			std::lock_guard l{m};
			if(!this->valid())
				throw std::runtime_error("invalid process handle.");
			using namespace std::chrono_literals;
			return this->wait_for(0s) != std::future_status::timeout;
		}
		inline constexpr bool operator[](uint64_t ns) const
		{
			std::lock_guard l{m};
			if(!this->valid())
				throw std::runtime_error("invalid process handle.");
			return this->wait_for(std::chrono::nanoseconds(ns)) != std::future_status::timeout;
		}

		inline constexpr Result &operator()()
		{
			std::lock_guard l{m};
			return get_result();
		}

		Result &operator()(uint64_t ns)
		{
			if(!(*this)[ns])
				throw timeout_throw_t{};
			std::lock_guard l{m};
			return get_result();
		}

		struct __rl_identifier {};
		void const * __rl_get_derived(__rl_identifier const *) const
		{ return this; }
	};

	template<>
	class ProcessHandle<void> : std::future<void>
	{
	public:
		ProcessHandle()
			{}
		ProcessHandle(default_init_t)
			{}
		ProcessHandle(bare_init_t)
			{}
		ProcessHandle(ProcessHandle<void> &&f): std::future<void>(std::move(f))
		{
		}
		ProcessHandle(std::future<void> &&f): std::future<void>(std::move(f))
		{
		}

		~ProcessHandle() { if(this->valid()) this->wait(); }

		inline constexpr operator bool() const
		{
			if(!this->valid())
				return true;
			using namespace std::chrono_literals;
			return this->wait_for(0s) != std::future_status::timeout;
		}
		bool operator[](uint64_t ns) const
		{
			if(!this->valid())
				return true;
			return this->wait_for(std::chrono::nanoseconds(ns)) != std::future_status::timeout;
		}

		inline constexpr void operator()()
		{
			if(!this->valid())
				return;
			this->get();
		}
		inline constexpr void operator()(uint64_t ns) {
			if(!this->valid())
				return;
			if(!(*this)[ns])
				throw timeout_throw_t{};
		}

		void __rl_swap(ProcessHandle<void> &rhs)
		{
			std::future<void> x = std::move(*this);
			(std::future<void> &)*this = std::move((std::future<void> &)rhs);
			(std::future<void> &)rhs = std::move(x);
		}
	};

	template<class Fn, class ...Args>
	[[nodiscard]]
	inline constexpr auto spawn_process(Fn &&fn, Args&&...args) ->
		ProcessHandle<
			std::invoke_result_t<std::decay_t<Fn>, std::decay_t<Args>...>>
	{
		return std::async(
			std::launch::async,
			std::forward<Fn>(fn), std::forward<Args>(args)...);
	}

#endif


// make all structs and unions, etc. aligned to 1 byte, and cut out any padding bytes.
#pragma pack(1)

	template<class PEnum, class IEnum>
	class EnumConstant {
	public:
		IEnum __rl_v;
		typedef ::std::underlying_type_t<IEnum> int_t;
		constexpr EnumConstant(IEnum v): __rl_v(v)
		{}
		constexpr operator IEnum() const { return __rl_v; }
		explicit constexpr operator int_t() const { return (int_t) __rl_v; }
		constexpr IEnum __rl_switch() const { return (int_t) __rl_v; }
	};

	template<class T>
	struct auto_type_wrapper { typedef T type; };
	template<class PEnum, class IEnum>
	struct auto_type_wrapper<EnumConstant<PEnum, IEnum>> {
		typedef std::remove_pointer_t<PEnum> type;
	};
	template<class PEnum, class IEnum>
	struct auto_type_wrapper<EnumConstant<PEnum, IEnum> &> {
		typedef std::remove_pointer_t<PEnum> type;
	};
	template<class PEnum, class IEnum>
	struct auto_type_wrapper<EnumConstant<PEnum, IEnum> &&> {
		typedef std::remove_pointer_t<PEnum> type;
	};
	template<class PEnum, class IEnum>
	struct auto_type_wrapper<EnumConstant<PEnum, IEnum> const &> {
		typedef std::remove_pointer_t<PEnum> type;
	};
	template<class PEnum, class IEnum>
	struct auto_type_wrapper<EnumConstant<PEnum, IEnum> const &&> {
		typedef std::remove_pointer_t<PEnum> type;
	};

	template<class T>
	using auto_t = auto_type_wrapper<T>::type;
	template<class T>
	constexpr auto_t<T &&> mk_auto(T &&v) { return static_cast<auto_t<T &&>>(v); }

	struct voidthrow_t {};

	nullptr_t const null {};

	inline constexpr bool &swap(bool &lhs, bool &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr char &swap(char &lhs, char &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr float &swap(float &lhs, float &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr double &swap(double &lhs, double &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::uint8_t &swap(std::uint8_t &lhs, std::uint8_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::uint16_t &swap(std::uint16_t &lhs, std::uint16_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::uint32_t &swap(std::uint32_t &lhs, std::uint32_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::uint64_t &swap(std::uint64_t &lhs, std::uint64_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::int8_t &swap(std::int8_t &lhs, std::int8_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::int16_t &swap(std::int16_t &lhs, std::int16_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::int32_t &swap(std::int32_t &lhs, std::int32_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	inline constexpr std::int64_t &swap(std::int64_t &lhs, std::int64_t &rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }
	template<class T>
	inline constexpr T *&swap(T *&lhs, T *&rhs) { auto x = lhs; lhs = rhs; rhs = x; return lhs; }

	template<class Lhs, class Rhs>
	inline constexpr auto swap(Lhs &lhs, Rhs &&rhs) -> decltype(lhs.__rl_swap(rhs))
	{
		return lhs.__rl_swap((Rhs &&)rhs);
	}

	// used in swap impls to ensure constant fields get swapped properly.
	template<class T>
	constexpr T & unconst(T & v) { return v; }
	template<class T>
	constexpr T & unconst(T && v) { return v; }
	template<class T>
	constexpr T & unconst(T const& v) { return const_cast<T &>(v); }
	template<class T>
	constexpr T & unconst(T const&& v) { return const_cast<T &>(v); }

	template<class T>
	inline constexpr T & raw_swap(T &x, T &y) {
		std::uintptr_t px = (std::uintptr_t)&x;
		std::uintptr_t py = (std::uintptr_t)&y;
		if constexpr(sizeof(T) >= 8) {
			for(unsigned offset = 0; offset < (sizeof(T) & ~7); offset+=8)
				swap(*(std::uint64_t *)(px+offset), *(std::uint64_t*)(py+offset));
		}
		if constexpr(sizeof(T) & 4) {
			constexpr unsigned offset = sizeof(T) & ~7;
			swap(*(std::uint32_t *)(px+offset), *(std::uint32_t *)(py+offset));
		}
		if constexpr(sizeof(T) & 2) {
			constexpr unsigned offset = sizeof(T) & ~3;
			swap(*(std::uint16_t *)(px+offset), *(std::uint16_t *)(py+offset));
		}
		if constexpr(sizeof(T) & 1) {
			constexpr unsigned offset = sizeof(T) & ~1;
			swap(*(std::uint8_t *)(px+offset), *(std::uint8_t *)(py+offset));
		}

		return x;
	}

	template<class T>
	class BasicRangeIterator {
		T start; T end;
	public:
		BasicRangeIterator() = delete;
		BasicRangeIterator(BasicRangeIterator<T> const&) = delete;
		BasicRangeIterator(BasicRangeIterator<T> &&) = delete;
		BasicRangeIterator<T> &operator=(BasicRangeIterator<T> const&) = delete;
		BasicRangeIterator<T> &operator=(BasicRangeIterator<T> &&) = delete;

		constexpr BasicRangeIterator(T start, T end):
			start(start),
			end(end)
		{ }

		constexpr BasicRangeIterator<T> &operator++() { ++start; return *this; }
		constexpr BasicRangeIterator<T> operator++(int) const
			{ BasicRangeIterator<T> x = *this; ++start; return x; }
		constexpr BasicRangeIterator<T> &operator--() { --start; return *this; }
		constexpr BasicRangeIterator<T> operator--(int) const
			{ BasicRangeIterator<T> x = *this; --start; return x; }
		constexpr operator bool() const { return start != end; }
		constexpr T operator()() const { return start; }
		constexpr T operator*() const { return start; }

		constexpr T __rl_value_of() const { return start; };
	};

	template<class T>
	class BoundedRangePtrIterator {
		T * base;
		uint32_t start; uint32_t end;
	public:
		BoundedRangePtrIterator() = delete;
		BoundedRangePtrIterator(BoundedRangePtrIterator<T> const&) = delete;
		BoundedRangePtrIterator(BoundedRangePtrIterator<T> &&) = delete;
		BoundedRangePtrIterator<T> &operator=(BoundedRangePtrIterator<T> const&) = delete;
		BoundedRangePtrIterator<T> &operator=(BoundedRangePtrIterator<T> &&) = delete;

		constexpr BoundedRangePtrIterator(T * base, uint32_t start, uint32_t end):
			base(base),
			start(start),
			end(end)
		{}

		constexpr BoundedRangePtrIterator<T> &operator++() { ++start; return *this; }
		constexpr BoundedRangePtrIterator<T> operator++(int)
			{ BoundedRangePtrIterator<T> x = *this; ++start; return x; }
		constexpr BoundedRangePtrIterator<T> &operator--() { --start; return *this; }
		constexpr BoundedRangePtrIterator<T> operator--(int)
			{ BoundedRangePtrIterator<T> x = *this; --start; return x; }
		constexpr operator bool() const { return start != end; }
		constexpr uint32_t operator()() const { return start; }
		constexpr T& operator*() const { return base[start]; }
		constexpr T* operator->() const
			requires requires { requires(std::is_pointer_v<T>); }
			{ return start; }

		constexpr T & __rl_value_of() const { return base[start]; };
	};

	template<class T, class E>
	class TableIterator {
		T * base;
		std::uint16_t start; std::uint16_t end;
	public:
		TableIterator() = delete;
		TableIterator(TableIterator<T,E> const&) = delete;
		TableIterator(TableIterator<T,E> &&) = delete;
		TableIterator<T,E> &operator=(TableIterator<T,E> const&) = delete;
		TableIterator<T,E> &operator=(TableIterator<T,E> &&) = delete;

		constexpr TableIterator(T * base, std::uint16_t start, std::uint16_t end):
			base(base),
			start(start),
			end(end)
		{}

		constexpr TableIterator<T,E> &operator++() { ++start; return *this; }
		constexpr TableIterator<T,E> operator++(int)
			{ TableIterator<T,E> x = *this; ++start; return x; }
		constexpr TableIterator<T,E> &operator--() { --start; return *this; }
		constexpr TableIterator<T,E> operator--(int)
			{ TableIterator<T,E> x = *this; --start; return x; }
		constexpr operator bool() const { return start != end; }
		constexpr E operator()() const { return E(start); }
		constexpr T& operator*() const { return base[start]; }
		constexpr T* operator->() const
			requires requires { requires(std::is_pointer_v<T>); }
			{ return start; }

		constexpr T & __rl_value_of() const { return base[start]; };
	};

	template<class T>
	class BoundedRangePtr;

	template<class T>
	class RangePtr
	{
		T * m_data;
	public:
		constexpr explicit RangePtr(T * data):
			m_data(data) {}
		inline constexpr RangePtr() = default;
		inline constexpr RangePtr(bare_init_t) {}
		constexpr RangePtr(default_init_t):
			m_data(nullptr) {}
		constexpr RangePtr(nullptr_t):
			m_data(nullptr) {}
		inline constexpr T & operator[](size_t i) const
			{ return m_data[i]; }

		inline constexpr operator bool() const { return m_data; }
		inline constexpr bool operator!() const { return !m_data; }
		inline constexpr T & operator*() const { return *m_data; }
		inline constexpr operator T*() const { return m_data; }
		inline constexpr T * operator->() const { return m_data; }

		constexpr operator RangePtr<T const>() const
			{ return RangePtr<T const>(m_data); }

		constexpr RangePtr<T> operator+(size_t i) const
			{ return RangePtr<T>(m_data+i); }
		constexpr RangePtr<T> & operator+=(size_t i)
			{ m_data += i; return *this; }
		constexpr RangePtr<T> &operator++(void)
			{ ++m_data; return *this; }
		constexpr RangePtr<T> operator++(int)
			{ return RangePtr<T>(m_data++); }
		constexpr RangePtr<T> operator-(size_t i) const
			{ return RangePtr<T>(m_data-i); }
		constexpr RangePtr<T> & operator-=(size_t i)
			{ m_data -= i; return *this; }
		constexpr RangePtr<T> &operator--(void)
			{ --m_data; return *this; }
		constexpr RangePtr<T> &operator--(int)
			{ return RangePtr<T>(m_data--); }

		constexpr RangePtr<T> __rl_unsized_slice() const { return *this; }

		constexpr BoundedRangePtr<T> __rl_slice_for(uint32_t range) const { return BoundedRangePtr<T>(m_data, range); }
		constexpr RangePtr<T> __rl_slice_from(uint32_t start) const { return RangePtr<T>(m_data+start); }
		constexpr RangePtr<T> __rl_slice_after(uint32_t start) const { return RangePtr<T>(m_data+start+1); }
		constexpr BoundedRangePtr<T> __rl_slice_to(uint32_t start) const { return BoundedRangePtr<T>(m_data, start+1); }
		constexpr BoundedRangePtr<T> __rl_slice_until(uint32_t start) const { return BoundedRangePtr<T>(m_data, start); }
		constexpr BoundedRangePtr<T> __rl_slice_from_for(uint32_t start, uint32_t range) const { return BoundedRangePtr<T>(m_data+start, range); }
		constexpr BoundedRangePtr<T> __rl_slice_from_until(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start, to-start); }
		constexpr BoundedRangePtr<T> __rl_slice_from_to(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start, to-start+1); }
		constexpr BoundedRangePtr<T> __rl_slice_after_for(uint32_t start, uint32_t range) const { return BoundedRangePtr<T>(m_data+start+1, range); }
		constexpr BoundedRangePtr<T> __rl_slice_after_until(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start+1, to-start-1); }
		constexpr BoundedRangePtr<T> __rl_slice_after_to(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start+1, to-start); }

		inline constexpr void __rl_swap(RangePtr<T> & rhs) {
			__rl::swap(m_data, rhs.m_data);
		}
	};


	template<class T>
	// T[#], including a runtime size.
	class BoundedRangePtr
	{
		T * m_data;
		uint32_t m_range;
	public:
		constexpr BoundedRangePtr(default_init_t):
			m_data(nullptr), m_range(0) {}
		constexpr BoundedRangePtr(nullptr_t):
			m_data(nullptr), m_range(0) {}
		constexpr BoundedRangePtr() = default;
		inline constexpr BoundedRangePtr(bare_init_t) {}
		constexpr BoundedRangePtr(T * data, uint32_t range):
			m_data(data), m_range(range) { }

		constexpr operator RangePtr<T>() const { return RangePtr<T>(m_data); }
		constexpr operator BoundedRangePtr<T const>() const
			{ return BoundedRangePtr<T const>(m_data, m_range); }

		constexpr T & operator[](size_t i) const
			{ if(i >= m_range) throw "out of bounds"; return m_data[i]; }

		constexpr operator bool() const { return m_range; }
		constexpr bool operator!() const { return !m_range; }
		constexpr T & operator*() const { return *m_data; }
		constexpr operator T*() const { return m_data; }

		constexpr uint32_t __rl_count() const { return m_range; }
		constexpr uint32_t& __rl_count() { return m_range; }

		constexpr BoundedRangePtr<T> __rl_sized_slice() const { return *this; }
		constexpr RangePtr<T> __rl_unsized_slice() const { return RangePtr<T>(m_data); }

		constexpr BoundedRangePtr<T> __rl_slice_for(uint32_t range) const { return BoundedRangePtr<T>(m_data, range); }
		constexpr BoundedRangePtr<T> __rl_slice_from(uint32_t start) const { return BoundedRangePtr<T>(m_data+start, m_range-start); }
		constexpr BoundedRangePtr<T> __rl_slice_after(uint32_t start) const { return BoundedRangePtr<T>(m_data+start+1, m_range-start-1); }
		constexpr BoundedRangePtr<T> __rl_slice_to(uint32_t start) const { return BoundedRangePtr<T>(m_data, start+1); }
		constexpr BoundedRangePtr<T> __rl_slice_until(uint32_t start) const { return BoundedRangePtr<T>(m_data, start); }
		constexpr BoundedRangePtr<T> __rl_slice_from_for(uint32_t start, uint32_t range) const { return BoundedRangePtr<T>(m_data+start, range); }
		constexpr BoundedRangePtr<T> __rl_slice_from_until(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start, to-start); }
		constexpr BoundedRangePtr<T> __rl_slice_from_to(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start, to-start+1); }
		constexpr BoundedRangePtr<T> __rl_slice_after_for(uint32_t start, uint32_t range) const { return BoundedRangePtr<T>(m_data+start+1, range); }
		constexpr BoundedRangePtr<T> __rl_slice_after_until(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start+1, to-start-1); }
		constexpr BoundedRangePtr<T> __rl_slice_after_to(uint32_t start, uint32_t to) const { return BoundedRangePtr<T>(m_data+start+1, to-start); }

		inline constexpr void __rl_swap(BoundedRangePtr<T> & rhs) {
			__rl::swap(m_data, rhs.m_data);
			__rl::swap(m_range, rhs.m_range);
		}
	};

	// []
	template<class T>
	constexpr RangePtr<T> unsized_slice(T * ptr) { return RangePtr<T>(ptr); }
	template<class T>
	constexpr RangePtr<T const> unsized_slice(T const * ptr)
		{ return RangePtr<T const>(ptr); }
	template<class T>
	inline constexpr auto unsized_slice(T && collection)
		-> decltype(collection.__rl_unsized_slice())
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_unsized_slice(); }

	// [#]
	template<class T> inline constexpr void sized_slice(T * ptr)
		{ static_assert(false, "Cannot take auto-sized slice of pointer"); }
	template<class T> inline constexpr void sized_slice(T const * ptr)
		{ static_assert(false, "Cannot take auto-sized slice of pointer"); }
	template<class T> inline constexpr auto sized_slice(T && collection)
		-> decltype(collection.__rl_sized_slice())
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_sized_slice(); }

	// [TO y]
	template<class T> constexpr BoundedRangePtr<T> slice_to(T * ptr, uintptr_t index)
		{ return BoundedRangePtr<T>(ptr, index+1); }
	template<class T> constexpr BoundedRangePtr<T const> slice_to(T const * ptr, uintptr_t index)
		{ return BoundedRangePtr<T const>(ptr, index+1); }
	template<class T, class To> inline constexpr auto slice_to(T && collection, To && to)
		-> decltype(collection.__rl_slice_to((To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_to((To&&)to); }

	// [UNTIL y]
	template<class T> constexpr BoundedRangePtr<T> slice_until(T * ptr, uintptr_t index)
		{ return BoundedRangePtr<T>(ptr, index); }
	template<class T> constexpr BoundedRangePtr<T const> slice_until(T const * ptr, uintptr_t index)
		{ return BoundedRangePtr<T const>(ptr, index); }
	template<class T, class To> inline constexpr auto slice_until(T && collection, To && to)
		-> decltype(collection.__rl_slice_until((To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_until((To&&)to); }

	// [FOR n]
	template<class T> constexpr BoundedRangePtr<T> slice_for(T * ptr, ::uintptr_t _for)
		{ return BoundedRangePtr<T>(ptr, _for); }
	template<class T> constexpr BoundedRangePtr<T const> slice_for(T const * ptr, ::uintptr_t _for)
		{ return BoundedRangePtr<T const>(ptr, _for); }
	template<class T, class For> inline constexpr auto slice_for(T && collection, For && _for)
		-> decltype(collection.__rl_slice_for((For&&)_for))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_for((For&&)_for); }

	// [FROM x]
	template<class T> constexpr RangePtr<T> slice_from(T * ptr, uintptr_t from)
		{ return RangePtr<T>(ptr+from); }
	template<class T> constexpr RangePtr<T const> slice_from(T const * ptr, uintptr_t from)
		{ return RangePtr<T const>(ptr+from); }
	template<class T, class From> inline constexpr auto slice_from(T && collection, From && from)
		-> decltype(collection.__rl_slice_from((From&&)from))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_from((From&&)from); }

	// [AFTER x]
	template<class T> constexpr RangePtr<T> slice_after(T * ptr, uintptr_t from)
		{ return RangePtr<T>(ptr+from+1); }
	template<class T> constexpr RangePtr<T const> slice_after(T const * ptr, uintptr_t from)
		{ return RangePtr<T const>(ptr+from+1); }
	template<class T, class From> inline constexpr auto slice_after(T && collection, From && from)
		-> decltype(collection.__rl_slice_after((From&&)from))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_after((From&&)from); }

	// [FROM x FOR n]
	template<class T> constexpr BoundedRangePtr<T> slice_from_for(
		T * ptr,
		::uintptr_t from,
		::uintptr_t _for)
		{ return BoundedRangePtr<T>(ptr+from, _for); }
	template<class T> constexpr BoundedRangePtr<T const> slice_from_for(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t _for)
		{ return BoundedRangePtr<T const>(ptr+from, _for); }

	template<class T, class From, class For>
	inline constexpr auto slice_from_for(T && collection, From&& from, For&& _for)
		-> decltype(collection.__rl_slice_from_for((From&&)from, (For&&)_for))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_from_for((From&&)from, (For&&)_for); }

	// [FROM x TO y]
	template<class T> constexpr BoundedRangePtr<T> slice_from_to(
		T * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T>(ptr+from, (to-from)+1); }
	template<class T> constexpr BoundedRangePtr<T const> slice_from_to(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T const>(ptr+from, (to-from)+1); }

	template<class T, class From, class To>
	inline constexpr auto slice_from_to(T && collection, From &&from, To &&to)
		-> decltype(collection.__rl_slice_from_to((From &&)from, (To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_from_to((From &&)from, (To&&)to); }

	// [FROM x UNTIL y]
	template<class T> constexpr BoundedRangePtr<T> slice_from_until(
		T * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T>(ptr+from, (to-from)); }
	template<class T> constexpr BoundedRangePtr<T const> slice_from_until(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T const>(ptr+from, (to-from)); }

	template<class T, class From, class To>
	inline constexpr auto slice_from_until(T && collection, From &&from, To &&to)
		-> decltype(collection.__rl_slice_from_until((From &&)from, (To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_from_until((From &&)from, (To&&)to); }

	// [AFTER x FOR n]
	template<class T> constexpr BoundedRangePtr<T> slice_after_for(
		T * ptr,
		::uintptr_t from,
		::uintptr_t _for)
		{ return BoundedRangePtr<T>(ptr+from+1, _for); }
	template<class T> constexpr BoundedRangePtr<T const> slice_after_for(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t _for)
		{ return BoundedRangePtr<T const>(ptr+from+1, _for); }

	template<class T, class From, class For>
	inline constexpr auto slice_after_for(T && collection, From&& from, For&& _for)
		-> decltype(collection.__rl_slice_after_for((From&&)from, (For&&)_for))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_after_for((From&&)from, (For&&)_for); }

	// [AFTER x TO y]
	template<class T> constexpr BoundedRangePtr<T> slice_after_to(
		T * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T>(ptr+from+1, (to-from)); }
	template<class T> constexpr BoundedRangePtr<T const> slice_after_to(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T const>(ptr+from+1, (to-from)); }

	template<class T, class From, class To>
	inline constexpr auto slice_after_to(T && collection, From &&from, To &&to)
		-> decltype(collection.__rl_slice_after_to((From &&)from, (To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_after_to((From &&)from, (To&&)to); }

	// [AFTER x UNTIL y]
	template<class T> constexpr BoundedRangePtr<T> slice_after_until(
		T * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T>(ptr+from+1, (to-from)-1); }
	template<class T> constexpr BoundedRangePtr<T const> slice_after_until(
		T const * ptr,
		::uintptr_t from,
		::uintptr_t to)
		{ return BoundedRangePtr<T const>(ptr+from+1, (to-from)-1); }

	template<class T, class From, class To>
	inline constexpr auto slice_after_until(T && collection, From &&from, To &&to)
		-> decltype(collection.__rl_slice_after_until((From &&)from, (To&&)to))
		requires requires { requires(!std::is_pointer_v<T>); }
		{ return collection.__rl_slice_after_until((From &&)from, (To&&)to); }

	template<class Ret, unsigned kSize>
	class array
	{
	private:
		std::decay_t<Ret> m_entries[kSize];
	public:
		typedef Ret arr_t[kSize];

		static constexpr char const * __rl_type_name_v = "[]";

		struct __rl_identifier;
		constexpr std::size_t __rl_real_sizeof(__rl_identifier const *) const
			{ return sizeof(m_entries); }

		constexpr array() {}
		constexpr array(::__rl::default_init_t)
		{
			for(size_t i = 0; i < kSize; i++)
				new (&m_entries[i]) Ret(::__rl::default_init);
		}
		constexpr array(::__rl::bare_init_t)
		{
			for(size_t i = 0; i < kSize; i++)
				new (&m_entries[i]) Ret(::__rl::bare_init);
		}
		template<class ...Args>
		constexpr array(Args&&...args)
			requires requires{
				requires(sizeof...(Args) == kSize);
				requires((...&&std::is_constructible_v<Ret, Args &&>));
			}:
			m_entries{(Args&&)(args)...}
		{
		}

		template<class Arg>
		constexpr array(Arg&& arg)
			requires requires{
				requires(kSize > 1);
				requires(std::is_constructible_v<Ret, Arg&&>);
				requires(!std::is_same_v<std::decay_t<Arg>, default_init_t>);
				requires(!std::is_same_v<std::decay_t<Arg>, bare_init_t>);
			}
		{
			for(size_t i = 0; i < kSize; i++)
				new (&m_entries[i]) Ret((Arg&&)arg);
		}

		constexpr auto __rl_value_of() const { return m_entries; };
		constexpr auto __rl_value_of() -> Ret(&)[] { return m_entries; };

		static constexpr unsigned size() { return kSize; }
		constexpr unsigned __rl_count() const { return kSize; }

		constexpr Ret &operator[](size_t i) { if(i >= kSize) throw "out of bounds"; return m_entries[i]; }
		constexpr Ret const& operator[](size_t i) const { if(i >= kSize) throw "out of bounds"; return m_entries[i]; }

		inline constexpr Ret &operator*() { return m_entries[0]; }
		inline constexpr Ret const& operator*() const { return m_entries[0]; }

		inline constexpr array<Ret, kSize> &__rl_swap(array<Ret, kSize> &rhs) {
			for(size_t i = 0; i < kSize; i++)
				__rl::swap(m_entries[i], rhs.m_entries[i]);
			return *this;
		}

		constexpr operator RangePtr<Ret>()
			{ return RangePtr<Ret>(&m_entries[0]); }
		constexpr operator BoundedRangePtr<Ret>()
			{ return BoundedRangePtr<Ret>(&m_entries[0], kSize); }

		constexpr operator RangePtr<Ret const>() const
			{ return RangePtr<Ret const>(&m_entries[0]); }
		constexpr operator BoundedRangePtr<Ret const>() const
			{ return BoundedRangePtr<Ret const>(&m_entries[0], kSize); }

		constexpr BoundedRangePtr<Ret> __rl_sized_slice()
			{ return BoundedRangePtr<Ret>(m_entries, kSize); }
		constexpr RangePtr<Ret> __rl_unsized_slice()
			{ return RangePtr<Ret>(m_entries); }
		constexpr BoundedRangePtr<Ret> __rl_slice_from(uint32_t start)
			{ return BoundedRangePtr<Ret>(m_entries+start, kSize - start); }
		constexpr BoundedRangePtr<Ret> __rl_slice_to(uint32_t range)
			{ return BoundedRangePtr<Ret>(m_entries, range+1); }
		constexpr BoundedRangePtr<Ret> __rl_slice_until(uint32_t range)
			{ return BoundedRangePtr<Ret>(m_entries, range); }
		constexpr BoundedRangePtr<Ret> __rl_slice_for(uint32_t range)
			{ return BoundedRangePtr<Ret>(m_entries, range); }
		constexpr BoundedRangePtr<Ret> __rl_slice_from_for(uint32_t start, uint32_t range)
			{ return BoundedRangePtr<Ret>(m_entries+start, range); }
		constexpr BoundedRangePtr<Ret> __rl_slice_from_to(uint32_t start, uint32_t to)
			{ return BoundedRangePtr<Ret>(m_entries+start, (to - start)+1); }
		constexpr BoundedRangePtr<Ret> __rl_slice_from_until(uint32_t start, uint32_t to)
			{ return BoundedRangePtr<Ret>(m_entries+start, (to - start)); }
		constexpr BoundedRangePtr<Ret> __rl_slice_after_for(uint32_t start, uint32_t range)
			{ return BoundedRangePtr<Ret>(m_entries+start+1, range); }
		constexpr BoundedRangePtr<Ret> __rl_slice_after_to(uint32_t start, uint32_t to)
			{ return BoundedRangePtr<Ret>(m_entries+start+1, (to - start)); }
		constexpr BoundedRangePtr<Ret> __rl_slice_after_until(uint32_t start, uint32_t to)
			{ return BoundedRangePtr<Ret>(m_entries+start+1, (to - start)-1); }

		constexpr BoundedRangePtr<Ret const> __rl_sized_slice() const
			{ return BoundedRangePtr<Ret const>(m_entries, kSize); }
		constexpr RangePtr<Ret const> __rl_unsized_slice() const
			{ return RangePtr<Ret const>(m_entries); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_from(uint32_t start) const
			{ return BoundedRangePtr<Ret const>(m_entries+start, kSize - start); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_to(uint32_t range) const
			{ return BoundedRangePtr<Ret const>(m_entries, range+1); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_until(uint32_t range) const
			{ return BoundedRangePtr<Ret const>(m_entries, range); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_for(uint32_t range) const
			{ return BoundedRangePtr<Ret const>(m_entries, range); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_from_for(uint32_t start, uint32_t range) const
			{ return BoundedRangePtr<Ret const>(m_entries+start, range); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_from_to(uint32_t start, uint32_t to) const
			{ return BoundedRangePtr<Ret const>(m_entries+start, (to - start)+1); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_from_until(uint32_t start, uint32_t to) const
			{ return BoundedRangePtr<Ret const>(m_entries+start, (to - start)); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_after_for(uint32_t start, uint32_t range) const
			{ return BoundedRangePtr<Ret const>(m_entries+start+1, range); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_after_to(uint32_t start, uint32_t to) const
			{ return BoundedRangePtr<Ret const>(m_entries+start+1, (to - start)); }
		constexpr BoundedRangePtr<Ret const> __rl_slice_after_until(uint32_t start, uint32_t to) const
			{ return BoundedRangePtr<Ret const>(m_entries+start+1, (to - start)-1); }
	};

	template<class T>
	inline constexpr int8_t cmp(T const * lhs, T const * rhs)
	{
		int8_t sign = -1;
		int8_t ne = lhs != rhs;
		sign = lhs < rhs ? sign : ne;
		return sign;
	}

	inline constexpr int8_t cmp(bool a, bool b)
	{
		int8_t sign = -1;
		int8_t ne = a != b;
		sign = a < b ? sign : ne;
		return sign;
	}

	template<class T, class U, class = std::enable_if_t<std::is_integral_v<std::common_type_t<T, U>>>>
	inline constexpr int8_t cmp(T lhs, U rhs)
	{
		int8_t sign = -1;
		int8_t ne = lhs != rhs;
		sign = lhs < rhs ? sign : ne;
		return sign;
	}

	template<class T, class U, class = std::enable_if_t<!std::is_integral_v<T> && !std::is_pointer_v<T>>>
	inline constexpr int8_t cmp(T const& lhs, U const& rhs)
	{
		return lhs.__rl_cmp(rhs);
	}

	class CreateTuple {};
	CreateTuple const createTuple;

	template<class ...Types>
	class Tuple : public std::tuple<Types...>
	{
	public:
		using std::tuple<Types...>::operator=;

		inline constexpr Tuple()
		{
			static_assert((std::is_default_constructible_v<Types> && ...));
		}

		inline constexpr Tuple(__rl::default_init_t) {
			__rl_visit([](auto &x) { __rl_constructor(x, default_init); });
		}
		inline constexpr Tuple(__rl::bare_init_t) {
			__rl_visit([](auto &x) { __rl_constructor(x, bare_init); });
		}

		template<class ...Types2>
		inline constexpr Tuple(
			std::enable_if_t<
				(...&&(std::is_constructible_v<Types, Types2&&>)),
				CreateTuple>,
			Types2&&... args):
			std::tuple<Types...>(static_cast<Types2&&>(args)...)
		{
		}

		template<class ...Types2>
		inline constexpr Tuple(Types2&&... args) requires requires {
			std::tuple<Types...>(static_cast<Types2&&>(args)...);
		}:
			std::tuple<Types...>(static_cast<Types2&&>(args)...)
		{
		}

		static constexpr size_t __rl_arity = sizeof...(Types);

		static constexpr char const * __rl_type_name_v = "Tuple";

		template<class TupleU,
			size_t i = 0,
			class = std::enable_if_t<__rl_arity == TupleU::__rl_arity>>
		inline constexpr int8_t __rl_cmp(TupleU const& rhs) const
		{
			if(auto c = __rl::cmp(std::get<i>(*this), std::get<i>(rhs)))
				return c;

			if constexpr(i == __rl_arity-1)
				return 0;
			else
				return this->template __rl_cmp<TupleU, i+1>(rhs);
		}

		Tuple<std::decay_t<Types>...> operator+() const {
			return *this;
		}

		template<class TupleU,
			size_t i = 0,
			class = std::enable_if_t<__rl_arity == TupleU::__rl_arity>>
		inline constexpr void __rl_swap(TupleU &rhs)
		{
			::__rl::swap(std::get<i>(*this), std::get<i>(rhs));

			if constexpr(i == __rl_arity-1)
				return;
			else
				return this->template __rl_swap<TupleU, i+1>(rhs);
		}

		template<class ...Types2>
		inline constexpr Tuple(Tuple<Types2...> const& rhs):
			std::tuple<Types...>(static_cast<std::tuple<Types2...> const&>(rhs))
		{
			static_assert(std::is_constructible_v<std::tuple<Types...>, std::tuple<Types2...> const&>);
		}
		template<class ...Types2>
		inline constexpr Tuple(Tuple<Types2...> && rhs):
			std::tuple<Types...>(static_cast<std::tuple<Types2...> &&>(rhs))
		{
			static_assert(std::is_constructible_v<std::tuple<Types...>, std::tuple<Types2...> &&>);
		}

		template<class Visitor, class ...Args>
		inline constexpr void __rl_visit(Visitor &&v, Args&&...args)
		{ this->template __rl_visit_all<0>(v, args...); }
		template<class Visitor, class ...Args>
		inline constexpr void __rl_visit(Visitor &&v, Args&&...args) const
		{ this->template __rl_visit_all<0>(v, args...); }

		template<class Visitor, class ...Args>
		inline constexpr void __rl_visit_reflect(Visitor &&v, Args&&...args)
		{ this->template __rl_visit_all_reflect<0>(v, args...); }
		template<class Visitor, class ...Args>
		inline constexpr void __rl_visit_reflect(Visitor &&v, Args&&...args) const
		{ this->template __rl_visit_all_reflect<0>(v, args...); }

	private:
		template<unsigned i, class Visitor, class ...Args>
		inline constexpr void __rl_visit_all(Visitor &&visit, Args&&...args)
		{
			visit(std::get<i>(*this), args...);
			if constexpr(i+1 < sizeof...(Types))
				__rl_visit_all<i+1>(visit, args...);
		}

		template<unsigned i, class Visitor, class ...Args>
		inline constexpr void __rl_visit_all(Visitor &&visit, Args&&...args) const
		{
			visit(std::get<i>(*this), args...);
			if constexpr(i+1 < sizeof...(Types))
				__rl_visit_all<i+1>(visit, args...);
		}

		template<unsigned i, class Visitor, class ...Args>
		inline constexpr void __rl_visit_all_reflect(Visitor &&visit, Args&&...args)
		{
			visit(i, std::get<i>(*this), args...);
			if constexpr(i+1 < sizeof...(Types))
				__rl_visit_all_reflect<i+1>(visit, args...);
		}
		template<unsigned i, class Visitor, class ...Args>
		inline constexpr void __rl_visit_all_reflect(Visitor &&visit, Args&&...args) const
		{
			visit(i, std::get<i>(*this), args...);
			if constexpr(i+1 < sizeof...(Types))
				__rl_visit_all_reflect<i+1>(visit, args...);
		}
	};

	template<class ...Types>
	Tuple<Types &&...> mk_tuple(Types&&...values) {
		return Tuple<Types&&...>(createTuple, static_cast<Types&&>(values)...);
	}

	template<class Types>
	Types && mk_tuple(Types&& values) {
		return static_cast<Types&&>(values);
	}

	constexpr default_init_t mk_tuple() { return default_init; };

	template<class T>
	inline constexpr void __rl_constructor(T &self)
	{
		new (&self) T(::__rl::default_init);
	}

	template<class T, class ...Args>
	inline constexpr void __rl_constructor(
		T &self,
		Args&&...args)
	{
		new (&self) T(std::forward<Args>(args)...);
	}

	template<class T, class Args, std::size_t ...Indices>
	inline constexpr void __rl_constructor_from_tuple_skip_first_elem_helper(
		T * self,
		Args && args,
		::std::index_sequence<Indices...>)
	{
		__rl_constructor(
			*self,
			::std::forward<
				typename ::std::tuple_element<Indices+1, Args>::type
			>(::std::get<Indices+1>(args))...
		);
	}

	template<class T, class Symbol, class ...Args>
	inline constexpr void __rl_constructor_from_tuple_skip_first_elem(
		T * self,
		Tuple<Symbol, Args...> &&args)
	{
		__rl_constructor_from_tuple_skip_first_elem_helper<
			T,
			std::tuple<Symbol, Args...>>(
				self,
				std::move(args),
				::std::make_index_sequence<sizeof...(Args)>{});

	}

	template<class E, class Ret, class Symbol>
	constexpr bool is_valid_table_arg
		= std::is_constructible_v<Ret, default_init_t>
		&& std::is_convertible_v<Symbol, E>;


	template<class E, class Ret, class Symbol, class... CtorArgs>
	constexpr bool is_valid_table_arg<E, Ret, __rl::Tuple<Symbol, CtorArgs...>>
		= std::is_constructible_v<Ret, CtorArgs...>
		&& std::is_convertible_v<Symbol, E>;

	template<size_t i, class Enum, class Symbol>
	constexpr bool is_enum_field_entry = Enum(i) == Enum(Symbol{});

	template<size_t i, class Enum, class Symbol, class ...Rest>
	constexpr bool is_enum_field_entry<i, Enum, Tuple<Symbol, Rest...>>
		= Enum(i) == Enum(Symbol{});

	template<class Enum, class... Args>
	struct table_checker {
		template<std::size_t... Indices>
		static constexpr bool is_enum_field_sequence_impl(
			std::index_sequence<Indices...>)
		{
			return (... && is_enum_field_entry<Indices, Enum, Args>);
		}

		static constexpr bool is_enum_field_sequence()
		{
			return is_enum_field_sequence_impl(
				::std::make_index_sequence<Enum::size()>{});
		}
	};

	template<class Ret, class Enum>
	class Table: public array<Ret, Enum::size()>
	{
	public:
		using array<Ret, Enum::size()>::array;
		using array<Ret, Enum::size()>::operator[];

		template<class... Args>
		inline constexpr Table(Args&&... args) requires requires {
			requires(sizeof...(args) == Enum::size());
			requires((...&&is_valid_table_arg<Enum, Ret, std::decay_t<Args>>));
			requires(table_checker<Enum, std::decay_t<Args>...>::is_enum_field_sequence());
		} {
			size_t i = 0;
			(__rl_constructor_from_tuple_skip_first_elem(&(*this)[i++], (Args&&)args), ...);
		}

		constexpr Ret &operator[](Enum i) { return (*this)[unsigned(i)]; }
		constexpr Ret const& operator[](Enum i) const { return (*this)[unsigned(i)]; }
	};

	// Loop iterators or 
	template<class T>
	constexpr BoundedRangePtrIterator<T> to_iter(BoundedRangePtr<T> & range)
	{ return BoundedRangePtrIterator<T>((T *)range, 0, range.__rl_count()); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(BoundedRangePtr<T> & range)
	{ return BoundedRangePtrIterator<T>((T *)range, range.__rl_count()-1, -1); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_iter(BoundedRangePtr<T> const& range)
	{ return BoundedRangePtrIterator<T>((T *)range, 0, range.__rl_count()); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(BoundedRangePtr<T> const& range)
	{ return BoundedRangePtrIterator<T>((T *)range, range.__rl_count()-1, -1); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_iter(BoundedRangePtr<T> && range)
	{ return BoundedRangePtrIterator<T>((T *)range, 0, range.__rl_count()); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(BoundedRangePtr<T> && range)
	{ return BoundedRangePtrIterator<T>((T *)range, range.__rl_count()-1, -1); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_iter(BoundedRangePtr<T> const&& range)
	{ return BoundedRangePtrIterator<T>((T *)range, 0, range.__rl_count()); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(BoundedRangePtr<T> const&& range)
	{ return BoundedRangePtrIterator<T>((T *)range, range.__rl_count()-1, -1); }

	/*template<class T>
	constexpr BoundedRangePtrIterator<T> to_iter(BoundedRangePtr<T> range)
	{ return BoundedRangePtrIterator<T>((T *)range, 0, range.__rl_count()); }

	template<class T>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(BoundedRangePtr<T> range)
	{ return BoundedRangePtrIterator<T>((T *)range, range.__rl_count()-1, -1); }*/

	template<class T, class E>
	constexpr TableIterator<T, E> to_iter(Table<T, E> &table)
	{ return TableIterator<T, E>(&table[0], 0, table.__rl_count()); }
	template<class T, class E>
	constexpr TableIterator<T const, E> to_iter(Table<T, E> const& table)
	{ return TableIterator<T const, E>(&table[0], 0, table.__rl_count()); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T> to_iter(array<T, N> &range)
	{ return BoundedRangePtrIterator<T>(&range[0], 0, range.__rl_count()); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(array<T, N> &range)
	{ return BoundedRangePtrIterator<T>(&range[0], range.__rl_count()-1, -1); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T const> to_iter(array<T, N> const& range)
	{ return BoundedRangePtrIterator<T const>(&range[0], 0, range.__rl_count()); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T const> to_rev_iter(array<T, N> const& range)
	{ return BoundedRangePtrIterator<T const>(&range[0], range.__rl_count()-1, -1); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T> to_iter(array<T, N> &&range)
	{ return BoundedRangePtrIterator<T>(&range[0], 0, range.__rl_count()); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T> to_rev_iter(array<T, N> &&range)
	{ return BoundedRangePtrIterator<T>(&range[0], range.__rl_count()-1, -1); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T const> to_iter(array<T, N> const&& range)
	{ return BoundedRangePtrIterator<T const>(&range[0], 0, range.__rl_count()); }

	template<class T, unsigned N>
	constexpr BoundedRangePtrIterator<T const> to_rev_iter(array<T, N> const&& range)
	{ return BoundedRangePtrIterator<T const>(&range[0], range.__rl_count()-1, -1); }

	// Loop iterator on unsigned integers: 0..n-1
	constexpr BasicRangeIterator<uint8_t> to_iter(uint8_t const& count)
		{ return BasicRangeIterator<uint8_t>(0, count); }

	constexpr BasicRangeIterator<uint8_t> to_rev_iter(uint8_t const& count)
		{ return BasicRangeIterator<uint8_t>(count-1, -1); }

	constexpr BasicRangeIterator<uint16_t> to_iter(uint16_t const& count)
		{ return BasicRangeIterator<uint16_t>(0, count); }

	constexpr BasicRangeIterator<uint16_t> to_rev_iter(uint16_t const& count)
		{ return BasicRangeIterator<uint16_t>(count-1, -1); }

	constexpr BasicRangeIterator<uint32_t> to_iter(uint32_t const& count)
		{ return BasicRangeIterator<uint32_t>(0, count); }

	constexpr BasicRangeIterator<uint32_t> to_rev_iter(uint32_t const& count)
		{ return BasicRangeIterator<uint32_t>(count-1, -1); }

	constexpr BasicRangeIterator<uint64_t> to_iter(uint64_t const& count)
		{ return BasicRangeIterator<uint64_t>(0, count); }

	constexpr BasicRangeIterator<uint64_t> to_rev_iter(uint64_t const& count)
		{ return BasicRangeIterator<uint64_t>(count-1, -1); }

	// Special initial check for signed integers.
	constexpr BasicRangeIterator<uint8_t> to_iter(int8_t const& count)
		{ return BasicRangeIterator<uint8_t>(0, count < 0 ? 0 : count); }

	constexpr BasicRangeIterator<uint8_t> to_rev_iter(int8_t const& count)
		{ return BasicRangeIterator<uint8_t>(count<0?-1: count-1, -1); }

	constexpr BasicRangeIterator<uint16_t> to_iter(int16_t const& count)
		{ return BasicRangeIterator<uint16_t>(0, count < 0 ? 0 : count); }

	constexpr BasicRangeIterator<uint16_t> to_rev_iter(int16_t const& count)
		{ return BasicRangeIterator<uint16_t>(count<0?-1: count-1, -1); }

	constexpr BasicRangeIterator<uint32_t> to_iter(int32_t const& count)
		{ return BasicRangeIterator<uint32_t>(0, count < 0 ? 0 : count); }

	constexpr BasicRangeIterator<uint32_t> to_rev_iter(int32_t const& count)
		{ return BasicRangeIterator<uint32_t>(count<0?-1: count-1, -1); }

	constexpr BasicRangeIterator<uint64_t> to_iter(int64_t const& count)
		{ return BasicRangeIterator<uint64_t>(0, count<0?0: count); }

	constexpr BasicRangeIterator<uint64_t> to_rev_iter(int64_t const& count)
		{ return BasicRangeIterator<uint64_t>(count<0?-1: count-1, -1); }

	// Identity for custom iterators...
	template<class T>
	constexpr T && to_iter(T &&it)
		// make sure we do not accidentally overwrite the range iterators.
		requires requires { requires(!std::is_integral_v<std::decay_t<T>>); }
		{ return (T&&)it; }
	template<class T>
	constexpr T && to_rev_iter(T &&it)
		requires requires { requires(!std::is_integral_v<std::decay_t<T>>); }
		{ return (T&&)it; }


	template<class T>
	class AnyCast {
		T && ref;

		AnyCast() = delete;
		AnyCast(AnyCast<T> &&) = delete;
		AnyCast(AnyCast<T> const&) = delete;
	public:
		AnyCast(T && ref): ref((T&&)ref) {}

		inline constexpr operator T&&() const { return (T&&)ref; }

		template<class U>
		inline constexpr operator U() const
		{
			if constexpr(std::is_pointer_v<U> && std::is_integral_v<std::decay_t<T>>) {
				return U(static_cast<std::uintptr_t>(ref));
			} else {
				return U((T&&)ref);
			}
		}
	};

	template<class T>
	[[nodiscard]]
	inline constexpr AnyCast<T&&> any_cast(T && ref) { return (T&&)ref; }

	template<class ...Args>
	class AnyFactoryCast {

		std::tuple<Args...> args;
	public:
		AnyFactoryCast(Args&&...args): args((Args&&)args...) {}

		template<class U>
		inline constexpr operator U() const requires requires(Args&&...args) {
			U::__rl_factory((Args&&)args...);
		}
		{
			return std::apply([](Args...args) {
				return U::__rl_factory((Args)args...);
			}, args);
		}
	};

	template<class ...Args>
	[[nodiscard]]
	inline constexpr AnyFactoryCast<Args...> any_factory_cast(Args&&...args) {
		return AnyFactoryCast<Args...>((Args&&)args...);
	}

	template<class Ret>
	using unsized_array = Ret[];

	template<class T> constexpr T __rl_cast() { return ::__rl::default_init; }
	template<class T, class ...Args>
	constexpr T __rl_cast(Args&&...args)
	{
		return T(std::forward<Args>(args)...);
	}

	template<class T>
	inline constexpr void __rl_virtual_constructor(T &self)
	{
		self.__rl_virtual_constructor(static_cast<T::__rl_identifier const *>(nullptr), ::__rl::default_init);
	}

	template<class T>
	inline constexpr void __rl_virtual_p_constructor(T * self)
	{
		self->__rl_virtual_constructor(static_cast<T::__rl_identifier const *>(nullptr), ::__rl::default_init);
	}


	template<class ...Args> inline constexpr void __rl_virtual_constructor(int &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class ...Args> inline constexpr void __rl_virtual_constructor(unsigned &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class ...Args> inline constexpr void __rl_virtual_constructor(short &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class ...Args> inline constexpr void __rl_virtual_constructor(unsigned short &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class ...Args> inline constexpr void __rl_virtual_constructor(bool &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class ...Args> inline constexpr void __rl_virtual_constructor(char &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }
	template<class T, class ...Args> inline constexpr void __rl_virtual_constructor(T * &self, Args&&...args) { __rl_constructor(self, std::forward<Args>(args)...); }

	template<class T, class ...Args>
	inline constexpr void __rl_virtual_constructor(
		T &self,
		Args&&...args)
	{
		self.__rl_virtual_constructor(static_cast<T::__rl_identifier const *>(nullptr), std::forward<Args>(args)...);
	}

	template<class T, class ...Args>
	inline constexpr void __rl_virtual_p_constructor(
		T * self,
		Args&&...args)
	{
		__rl_virtual_constructor(*self, std::forward<Args>(args)...);
	}

	template<class T>
	inline constexpr void __rl_p_constructor(T *self)
	{
		new (self) T(::__rl::default_init);
	}
	template<class T, class ...Args>
	inline constexpr void __rl_p_constructor(
		T *self,
		Args&&...args)
	{
		new (self) T(std::forward<Args>(args)...);
	}

	template<class T, class ...Args>
	inline constexpr void __rl_p_constructor(
		T &self,
		Args&&...args)
	{
		new (&*self) std::decay_t<decltype(*self)> (std::forward<Args>(args)...);
	}

	template<class T>
	inline constexpr void __rl_p_constructor(T &self)
	{
		new (&*self) std::decay_t<decltype(*self)> (__rl::default_init);
	}

	template<class T>
	inline constexpr void __rl_destructor(T &v)
	{
		v.~T();
	}
	template<class T>
	inline constexpr void __rl_destructor(T const& v)
	{
		v.~T();
	}

	template<class T>
	inline constexpr void __rl_p_destructor(T const& v)
	{
		__rl_destructor(*v);
	}


	inline constexpr uint64_t rotl(uint64_t v, uint8_t sh) { return std::rotl(v, sh); }
	inline constexpr uint32_t rotl(uint32_t v, uint8_t sh) { return std::rotl(v, sh); }
	inline constexpr uint16_t rotl(uint16_t v, uint8_t sh) { return std::rotl(v, sh); }
	inline constexpr uint8_t  rotl(uint8_t v, uint8_t sh) { return std::rotl(v, sh); }
	inline constexpr int64_t rotl(int64_t v, uint8_t sh) { return std::rotl((uint64_t)v, sh); }
	inline constexpr int32_t rotl(int32_t v, uint8_t sh) { return std::rotl((uint32_t)v, sh); }
	inline constexpr int16_t rotl(int16_t v, uint8_t sh) { return std::rotl((uint16_t)v, sh); }
	inline constexpr int8_t  rotl(int8_t v, uint8_t sh) { return std::rotl((uint8_t)v, sh); }
	inline constexpr uint64_t rotr(uint64_t v, uint8_t sh) { return std::rotr(v, sh); }
	inline constexpr uint32_t rotr(uint32_t v, uint8_t sh) { return std::rotr(v, sh); }
	inline constexpr uint16_t rotr(uint16_t v, uint8_t sh) { return std::rotr(v, sh); }
	inline constexpr uint8_t  rotr(uint8_t v, uint8_t sh)  { return std::rotr(v, sh); }
	inline constexpr int64_t rotr(int64_t v, uint8_t sh) { return std::rotr((uint64_t)v, sh); }
	inline constexpr int32_t rotr(int32_t v, uint8_t sh) { return std::rotr((uint32_t)v, sh); }
	inline constexpr int16_t rotr(int16_t v, uint8_t sh) { return std::rotr((uint16_t)v, sh); }
	inline constexpr int8_t  rotr(int8_t v, uint8_t sh)  { return std::rotr((uint8_t)v, sh); }

	template<class T>
	inline constexpr T & deref(T &v) { return v; }
	template<class T>
	inline constexpr T const& deref(T const& v) { return v; }
	template<class T>
	inline constexpr T && deref(T &&v) { return (T&&)v; }
	template<class T>
	inline constexpr T const&& deref(T const&& v) { return (T const&&)v; }
	template<class T>
	inline constexpr auto deref(T * v) -> decltype(deref(*v)) { return deref(*v); }
	template<class T>
	inline constexpr auto deref(T const * v) -> decltype(deref(*v)) { return deref(*v); }

	template<class T>
	using UnionTag = std::decay_t<T>::__rl_tag_enum;

	template<class T>
	constexpr T&& __rl_switch(T &&v)
		requires (!requires { v.__rl_switch(); })
	{ return v; }

	template<class T>
	constexpr auto __rl_switch(T &&v)
		requires requires { v.__rl_switch(); }
	{ return v.__rl_switch(); }

	template<class T>
	constexpr T&& __rl_pre_switch(T &&v)
		requires (!requires { v.__rl_pre_switch(); })
	{ return v; }

	template<class T>
	constexpr auto __rl_pre_switch(T &&v)
		requires requires { v.__rl_pre_switch(); }
	{ return v.__rl_pre_switch(); }


	template<class Type, class Enum, size_t count>
	class EnumWrapper
	{
	protected:
		typedef ::std::underlying_type_t<Enum> int_t;
		typedef ::std::make_unsigned_t<int_t> uint_t;

		Enum value;
	public:
		constexpr EnumWrapper(EnumConstant<Type *, Enum> v):
			value(v.__rl_v) { }
		constexpr EnumWrapper(Enum v):
			value(v) { }
		explicit constexpr EnumWrapper(int_t v):
			value((Enum)v) { }
		constexpr EnumWrapper(__rl::bare_init_t): EnumWrapper() {}
		constexpr EnumWrapper() = default;

		explicit constexpr operator int_t() const
			{ return (int_t) value; }
		explicit constexpr operator std::uint16_t() const
			requires requires { requires(sizeof(int_t) < 2); }
			{ return (std::uint16_t) value; }
		explicit constexpr operator std::uint32_t() const
			requires requires { requires(sizeof(int_t) < 4); }
			{ return (std::uint32_t) value; }
		explicit constexpr operator std::uint64_t() const
			requires requires { requires(sizeof(int_t) < 8); }
			{ return (std::uint64_t) value; }
		constexpr operator bool() const
			requires requires { requires(Type::__rl_truthy_members != 0); }
		{
			return Type::__rl_truthy_members & (std::uint64_t(1) << (int_t)value);
		}
		constexpr bool operator!() const
			requires requires { requires(Type::__rl_truthy_members != 0); }
		{
			return ~Type::__rl_truthy_members & (std::uint64_t(1) << (int_t)value);
		}
		constexpr Enum __rl_switch() const { return value; }
		constexpr Type __rl_pre_switch() const { throw nullptr; }
		static constexpr size_t size() { return count; }
		constexpr bool valid() const
		{
			return (uint_t)value < (uint_t)count;
		}
		constexpr bool operator==(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				== (int_t)value;
		}
		constexpr bool operator!=(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				!= (int_t)value;
		}
		constexpr bool operator<(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				< (int_t)value;
		}
		constexpr bool operator>(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				> (int_t)value;
		}
		constexpr bool operator<=(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				<= (int_t)value;
		}
		constexpr bool operator>=(Type const& rhs) const
		{
			return (int_t)static_cast<EnumWrapper<Type, Enum, count> const&>(rhs).value
				>= (int_t)value;
		}

		constexpr int8_t __rl_cmp(Type const& x) const
		{
			return __rl::cmp((int_t)value, (int_t)x.value);
		}


		template<class ...Symbols>
		static constexpr uint64_t FLAGS(Symbols... symbols)
		{
			uint64_t result = 0;
			((result |= (uint64_t)1 << (uint8_t)(Type)symbols), ...);
			return result;
		}


		inline constexpr Type &__rl_swap(
			EnumWrapper<Type, Enum, count> &rhs)
		{
			auto x = this->value;

			this->value = rhs.value;

			rhs.value = x;
			return static_cast<Type &>(*this);
		}
	};

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit_unbox(Fn &&fn, Obj &&obj, Args &&... args) requires requires {
		obj.__rl_unbox(std::forward<Fn>(fn), std::forward<Args>(args)...);
	};

	template<class T>
	class TaggedUnion: public Tuple<UnionTag<T>, T>
	{
	public:
		inline constexpr TaggedUnion() = default;
		inline constexpr TaggedUnion(bare_init_t): Tuple<UnionTag<T>, T>(bare_init)
			{}
		inline constexpr TaggedUnion(default_init_t)
			requires requires { requires((bool)T::__rl_has_default_member); }:
			Tuple<UnionTag<T>, T>(
				default_init,
				typename T::__rl_default_member_name{}(default_init))
			{}

		// Copy and move just do a raw copy without inspecting the tag.
		inline constexpr TaggedUnion(TaggedUnion<T> const& cpy):
			Tuple<UnionTag<T>, T>(cpy)
		{
		}
		inline constexpr TaggedUnion(TaggedUnion<T> & cpy):
			TaggedUnion((TaggedUnion<T> const&)cpy)
		{
		}
		inline constexpr TaggedUnion(TaggedUnion<T> && cpy):
			TaggedUnion((TaggedUnion<T> const&) cpy)
		{
		}

		// manually assemble from tag:value.
		inline constexpr TaggedUnion(UnionTag<T> tag, T val):
			Tuple<UnionTag<T>, T>(tag, val)
		{
		}

		/* This just causes trouble for POD types.
		{
			std::get<0>(*this) = std::get<0>(cpy);
			__rl::visit_unbox(
				[&](auto field) {
					__rl_constructor(
						std::get<1>(*this).__rl_get_field(field),
						std::move(std::get<1>(cpy).__rl_get_field(field)));
				},
				std::get<0>(*this));
		}*/

		// ctor for !Field
		template<class Arg1, class...ArgsN>
		inline constexpr TaggedUnion(Arg1&& a1, ArgsN&&... aN)
			requires requires {
				requires((bool)T::__rl_has_valueof_member);
				requires(std::is_constructible_v<T, Tuple<
					typename T::__rl_valueof_member_name,
					Arg1&&, ArgsN&&...>>);
			}
			{
				__builtin_memset(this, 0, sizeof(*this));
				new (this) Tuple<UnionTag<T>, T>(
					typename T::__rl_valueof_member_name{},
					Tuple<typename T::__rl_valueof_member_name, Arg1&&, ArgsN&&...>(
						typename T::__rl_valueof_member_name{},
						(Arg1&&)a1,
						((ArgsN&&)aN)...));
			}

		template<class Tag>
		inline constexpr TaggedUnion(Tag tag)
			requires requires{
				UnionTag<T>(std::declval<Tag>());
				T(std::declval<Tag>()(default_init));
			}
			{
				__builtin_memset(this, 0, sizeof(*this));
				new (this) Tuple<UnionTag<T>, T>(tag, tag(default_init));
			}

		template<class Tag, class... Values>
		inline constexpr TaggedUnion(Tuple<Tag, Values...> v)
			requires requires{
				UnionTag<T>(std::declval<Tag>());
				T(std::declval<Tuple<Tag, Values...>>());
			}
			{
				__builtin_memset(this, 0, sizeof(*this));
				new (this) Tuple<UnionTag<T>, T>(std::get<0>(v), std::move(v));
			}

		template<class Args>
		inline constexpr TaggedUnion<T> &operator=(Args&& a)
		{
			__rl_p_destructor(this);
			__rl_p_constructor(this, (Args&&)a);
			return *this;
		}

		inline constexpr TaggedUnion<T> &operator=(TaggedUnion<T> const& rhs)
		{
			__rl_p_destructor(this);
			__rl_p_constructor(this, rhs);
			return *this;
		}

		template<class Fn, class ...Args>
		inline constexpr void __rl_unbox(Fn &&fn, Args &&... args)
		{
			__rl::visit_unbox(
				[&](auto field) {
					fn(
						std::get<1>(*this).__rl_get_field(field),
						(Args&&)args...);
				},
				std::get<0>(*this));
		}
		template<class Fn, class ...Args>
		inline constexpr void __rl_unbox(Fn &&fn, Args &&... args) const
		{
			__rl::visit_unbox(
				[&](auto field) {
					fn(
						std::get<1>(*this).__rl_get_field(field),
						(Args&&)args...);
				},
				std::get<0>(*this));
		}

		inline constexpr void __rl_swap(TaggedUnion<T> &) { throw Tuple<char const *, char const *>("Cannot swap between tagged unions ATM", T::__rl_type_name_v); }

		inline constexpr operator bool() const
			requires requires { requires(T::__rl_truthy_members != 0); }
		{ return (bool) std::get<0>(*this); }
		inline constexpr bool operator!() const
			requires requires { requires(T::__rl_truthy_members != 0); }
		{ return !std::get<0>(*this); }

		inline constexpr auto & __rl_value_of()
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }
		inline constexpr auto & __rl_value_of() const
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }

		inline constexpr auto & operator*()
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }
		inline constexpr auto & operator*() const
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }

		inline constexpr auto * operator->()
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return &std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }
		inline constexpr auto * operator->() const
			requires requires { requires((bool) T::__rl_has_valueof_member); }
		{ return &std::get<1>(*this).__rl_get_field(typename T::__rl_valueof_member_name{}); }

		constexpr auto __rl_switch() const
			{ return std::get<0>(*this).__rl_switch(); }
		constexpr UnionTag<T> __rl_pre_switch() const
			{ return std::get<0>(*this); }

		/* We don't want virtual call overhead for tagged unions. We could add a special variant+syntax that does that.
		inline constexpr ~TaggedUnion()
		{
			__rl::visit_unbox(
				[&](auto field) {
					__rl_destructor(
						std::get<1>(*this).__rl_get_field(field));
				},
				std::get<0>(*this));
		}*/
	private:
		TaggedUnion(default_init_t)
			requires requires { requires(!T::__rl_has_default_member); }:
			Tuple<UnionTag<T>, T>(default_init)
			{}
	};



	inline constexpr int8_t structure(int8_t x) { return x; }
	inline constexpr int16_t structure(int16_t x) { return x; }
	inline constexpr int32_t structure(int32_t x) { return x; }
	inline constexpr int64_t structure(int64_t x) { return x; }
	inline constexpr uint8_t structure(uint8_t x) { return x; }
	inline constexpr uint16_t structure(uint16_t x) { return x; }
	inline constexpr uint32_t structure(uint32_t x) { return x; }
	inline constexpr uint64_t structure(uint64_t x) { return x; }
	inline constexpr double structure(double x) { return x; }
	inline constexpr float structure(float x) { return x; }

	template<class...T>
	inline constexpr Tuple<T...> const& structure(Tuple<T...> const& x) { return x; }

	template<class T>
	inline constexpr T const * structure(T const * x) { return x; }

	template<class T>
	inline constexpr auto structure(T const& x) { return x.__rl_structure(); }

	template<class T0, class T1, class ...T>
	inline constexpr Tuple<T0&&, T1&&, T&&...> single_ctor_arg(
		T0&&arg0,
		T1&&arg1,
		T&&...arg)
	{
		return mk_tuple(
			std::forward<T0>(arg0),
			std::forward<T1>(arg1),
			std::forward<T>(arg)...);
	}
	template<class T>
	constexpr T&& single_ctor_arg(T&&arg)
	{
		return std::forward<T&&>(arg);
	}
	constexpr default_init_t single_ctor_arg() { return default_init; }
/*
	template<class ...Types>
	struct auto_type_wrapper<Tuple<Types...>> {
		typedef Tuple<auto_t<::std::decay_t<Types>>...> type;
	};
	template<class ...Types>
	struct auto_type_wrapper<Tuple<Types...> &&> {
		typedef Tuple<auto_t<::std::decay_t<Types>>...> type;
	};
	template<class ...Types>
	struct auto_type_wrapper<Tuple<Types...> const&> {
		typedef Tuple<auto_t<::std::decay_t<Types>>...> type;
	};*/

	template<class Symbol>
	struct SymbolBase
	{
		inline constexpr Symbol operator()() const {
			return Symbol{};
		}
		template<class T, class ...Ts>
		inline constexpr Tuple<Symbol, T&&, Ts&&...> operator()(T&& arg, Ts&&...args) const {
			return mk_tuple(Symbol(), std::forward<T>(arg), std::forward<Ts>(args)...);
		}

		inline constexpr void __rl_swap(Symbol &) {}

		inline constexpr SymbolBase() {}
		inline constexpr SymbolBase(bare_init_t) {}
		inline constexpr SymbolBase(default_init_t) {}
	};

	struct TupleCtorHelper {} const tupleCtorHelper {};

	namespace constant
	{
		struct __t_less : public __rl::SymbolBase<__t_less> {} const __v_less{};
		struct __t_greater : public __rl::SymbolBase<__t_greater> {} const __v_greater{};
		struct __t_less_greater : public __rl::SymbolBase<__t_less_greater> {} const __v_less_greater{};
		struct __t_question_mark : public __rl::SymbolBase<__t_question_mark> {} const __v_question_mark{};
		struct __t_exclamation_mark : public __rl::SymbolBase<__t_exclamation_mark> {} const __v_exclamation_mark{};
		struct __t_less_minus : public __rl::SymbolBase<__t_less_minus> {} const __v_less_minus{};
	}

#ifdef __RL_FULL_FEATURES
	template<class T>
	class atomic : std::atomic<T>
	{
	public:
		using std::atomic<T>::atomic;

		atomic(default_init_t) requires requires { T(default_init); }: std::atomic<T>(T(default_init)) {}
		atomic(bare_init_t) requires requires { T(bare_init); }: std::atomic<T>(T(bare_init)) {}

		inline constexpr T operator()(constant::__t_less) const
		{ return this->load(std::memory_order_acquire); }
		/*inline constexpr T operator()(constant::__t_greater) const
		{ return this->load(std::memory_order_release); }*/
		inline constexpr T operator()(constant::__t_question_mark) const
		{ return this->load(std::memory_order_relaxed); }
		inline constexpr T operator()(constant::__t_exclamation_mark) const
		{ return this->load(std::memory_order_seq_cst); }
		inline constexpr T operator()(constant::__t_less_minus) const
		{ return this->load(std::memory_order_consume); }

		inline constexpr T operator+=(std::tuple<constant::__t_question_mark, T> v)
		{ return std::get<1>(v) + this->fetch_add(std::get<1>(v), std::memory_order_relaxed); }

		template<class V>
		inline constexpr void operator=(std::tuple<constant::__t_greater, V> v)
		{ this->store(std::get<1>(v), std::memory_order_release); }
		template<class V>
		inline constexpr void operator=(std::tuple<constant::__t_question_mark, V> v)
		{ this->store(std::get<1>(v), std::memory_order_relaxed); }
		template<class V>
		inline constexpr void operator=(std::tuple<constant::__t_exclamation_mark, V> v)
		{ this->store(std::get<1>(v), std::memory_order_seq_cst); }

		inline constexpr T __rl_swap(std::tuple<constant::__t_greater, T const&> v)
		{ return this->exchange(std::get<1>(v), std::memory_order_release); }
		inline constexpr T __rl_swap(std::tuple<constant::__t_less, T const&> v)
		{ return this->exchange(std::get<1>(v), std::memory_order_acquire); }
		inline constexpr T __rl_swap(std::tuple<constant::__t_less_greater, T const&> v)
		{ return this->exchange(std::get<1>(v), std::memory_order_acq_rel); }
		inline constexpr T __rl_swap(std::tuple<constant::__t_question_mark, T const&> v)
		{ return this->exchange(std::get<1>(v), std::memory_order_relaxed); }
		inline constexpr T __rl_swap(std::tuple<constant::__t_exclamation_mark, T const&> v)
		{ return this->exchange(std::get<1>(v), std::memory_order_seq_cst); }


		inline constexpr void __rl_swap(atomic<T> const&) { throw "Attempted to perform :=: on an atomic..."; }
	};
#endif


	inline constexpr void pause() noexcept {
		asm volatile("pause");
	}

	constexpr uint8_t popcnt(uint64_t x) noexcept
		{ return std::popcount(x); }
	constexpr uint8_t popcnt(int64_t x) noexcept
		{ return std::popcount((uint64_t)x); }
	constexpr uint8_t popcnt(uint32_t x) noexcept
		{ return std::popcount(x); }
	constexpr uint8_t popcnt(int32_t x) noexcept
		{ return std::popcount((uint32_t)x); }
	constexpr uint8_t popcnt(uint16_t x) noexcept
		{ return std::popcount(x); }
	constexpr uint8_t popcnt(int16_t x) noexcept
		{ return std::popcount((uint16_t)x); }
	constexpr uint8_t popcnt(uint8_t x) noexcept
		{ return std::popcount(x); }
	constexpr uint8_t popcnt(int8_t x) noexcept
		{ return std::popcount((uint8_t)x); }

	template<class T>
	constexpr uint8_t popcnt(T const& v)
		requires requires { v.__rl_popcnt(); }
		{ return v.__rl_popcnt(); }

	constexpr uint64_t first_0_bit(uint64_t x) noexcept { return (x+1) &~ x; }
	constexpr uint32_t first_0_bit(uint32_t x) noexcept { return (x+1) &~ x; }
	constexpr uint16_t first_0_bit(uint16_t x) noexcept { return (x+1) &~ x; }
	constexpr uint8_t  first_0_bit(uint8_t x) noexcept  { return (x+1) &~ x; }
	constexpr int64_t first_0_bit(int64_t x) noexcept { return int64_t(((uint64_t)x+1) &~ x); }
	constexpr int32_t first_0_bit(int32_t x) noexcept { return int32_t(((uint32_t)x+1) &~ x); }
	constexpr int16_t first_0_bit(int16_t x) noexcept { return int16_t(((uint16_t)x+1) &~ x); }
	constexpr int8_t  first_0_bit(int8_t x) noexcept  { return int8_t(((uint8_t)x+1) &~ x); }

	constexpr uint8_t first_0_pos(uint64_t x) noexcept
		{ return popcnt(uint64_t(first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(uint32_t x) noexcept
		{ return popcnt(uint32_t(first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(uint16_t x) noexcept
		{ return popcnt(uint16_t(first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(uint8_t x) noexcept
		{ return popcnt(uint8_t(first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(int64_t x) noexcept
		{ return popcnt(uint64_t((uint64_t)first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(int32_t x) noexcept
		{ return popcnt(uint32_t((uint32_t)first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(int16_t x) noexcept
		{ return popcnt(uint16_t((uint16_t)first_0_bit(x)-1)); }
	constexpr uint8_t first_0_pos(int8_t x) noexcept
		{ return popcnt(uint8_t((uint8_t)first_0_bit(x)-1)); }

	constexpr uint64_t first_1_bit(uint64_t x) noexcept { return -x & x; }
	constexpr uint32_t first_1_bit(uint32_t x) noexcept { return -x & x; }
	constexpr uint16_t first_1_bit(uint16_t x) noexcept { return -x & x; }
	constexpr uint8_t  first_1_bit(uint8_t x) noexcept  { return -x & x; }
	constexpr int64_t first_1_bit(int64_t x) noexcept { return -(uint64_t)x & x; }
	constexpr int32_t first_1_bit(int32_t x) noexcept { return -(uint32_t)x & x; }
	constexpr int16_t first_1_bit(int16_t x) noexcept { return -(uint16_t)x & x; }
	constexpr int8_t  first_1_bit(int8_t x) noexcept  { return -(uint8_t)x & x; }

	constexpr uint64_t last_1_pos(uint64_t x) noexcept {
		uint64_t r;
		asm volatile("lzcnt %1, %0": "=r"(r) : "r"(x));
		return x ? 63-r : 64;
	}
	constexpr uint32_t last_1_pos(uint32_t x) noexcept {
		uint64_t in = x;
		uint64_t r;
		asm volatile("lzcnt %1, %0": "=r"(r) : "r"(in));
		return x ? 63-r : 32;
	}
	constexpr uint32_t last_1_pos(uint16_t x) noexcept {
		uint64_t in = x;
		uint64_t r;
		asm volatile("lzcnt %1, %0": "=r"(r) : "r"(in));
		return x ? 63-r : 16;
	}
	constexpr uint8_t  last_1_pos(uint8_t x) noexcept  {
		uint64_t in = x;
		uint64_t r;
		asm volatile("lzcnt %1, %0": "=r"(r) : "r"(in));
		return x ? 63-r : 8;
	}

	constexpr uint64_t last_0_pos(uint64_t x) noexcept { x = ~x; return last_1_pos(x); }
	constexpr uint32_t last_0_pos(uint32_t x) noexcept { x = ~x; return last_1_pos(x); }
	constexpr uint16_t last_0_pos(uint16_t x) noexcept { x = ~x; return last_1_pos(x); }
	constexpr uint8_t  last_0_pos(uint8_t x) noexcept  { x = ~x; return last_1_pos(x); }

	// tzcnt
	constexpr uint8_t first_1_pos(uint64_t x) noexcept
		{ return popcnt(uint64_t(first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(uint32_t x) noexcept
		{ return popcnt(uint32_t(first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(uint16_t x) noexcept
		{ return popcnt(uint16_t(first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(uint8_t x) noexcept
		{ return popcnt(uint8_t(first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(int64_t x) noexcept
		{ return popcnt(uint64_t((uint64_t)first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(int32_t x) noexcept
		{ return popcnt(uint32_t((uint32_t)first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(int16_t x) noexcept
		{ return popcnt(uint16_t((uint16_t)first_1_bit(x)-1)); }
	constexpr uint8_t first_1_pos(int8_t x) noexcept
		{ return popcnt(uint8_t((uint8_t)first_1_bit(x)-1)); }


	constexpr uint64_t bswap(uint64_t x) noexcept { return std::byteswap(x); }
	constexpr int64_t bswap(int64_t x) noexcept { return std::byteswap(x); }
	constexpr uint32_t bswap(uint32_t x) noexcept { return std::byteswap(x); }
	constexpr int32_t bswap(int32_t x) noexcept { return std::byteswap(x); }
	constexpr uint16_t bswap(uint16_t x) noexcept { return std::byteswap(x); }
	constexpr int16_t bswap(int16_t x) noexcept { return std::byteswap(x); }
	constexpr uint8_t bswap(uint8_t x) noexcept { return std::byteswap(x); }
	constexpr int8_t bswap(int8_t x) noexcept { return std::byteswap(x); }

	template<class T>
	inline constexpr auto bswap(T const& x)
		requires requires{ x.__rl_bswap(); }
		{ return x.__rl_bswap(); }

	constexpr int8_t mask(bool x) noexcept { return -x; }

	// annotate a memory region as containing code that was modified. Might be a nop on some targets.
	inline constexpr void code_changed(Tuple<void const *, void const *> range) {
		__builtin___clear_cache(
			(char *)const_cast<void *>(std::get<0>(range)),
			(char *)const_cast<void *>(std::get<1>(range)));
	}

	inline constexpr void prefetch_code(void const * code) {
		// prefetch into L2, as we want the code in L1i, not L1d. Sadly, there is no way to prefetch dynamic addresses into L1i.
		// We also prefetch one more cacheline, since functions are rarely single-line.
		__builtin_prefetch(code,                  0, 2);
		__builtin_prefetch((char const *)code+64, 0, 2);
	}

	inline constexpr void prefetch_data(void const * data)
		{ __builtin_prefetch(data, 0); }

	inline constexpr void prefetch_data(void * data)
		{ __builtin_prefetch(data, 1); }

	inline constexpr void flush_cacheline(void const * data)
		{ asm volatile("clflush (%0)" :: "r"(data)); }

	inline constexpr void prefetch_write(void * data)
		{ __builtin_prefetch(data, 0); }
	inline constexpr void prefetch_read(void const * data)
		{ __builtin_prefetch(data, 1); }
	inline constexpr void prefetch_read_shortlived(void const * data)
		{ __builtin_prefetch(data, 1, 0); }

	template<class T>
	T random();
#ifdef __RL_FULL_FEATURES
	std::random_device random_device;
#else
#define random_device() 0xbabababau
#endif

	template<> inline constexpr std::uint8_t random<std::uint8_t>()
		{ return (std::uint8_t)random_device(); }
	template<> inline constexpr std::uint16_t random<std::uint16_t>()
		{ return (std::uint16_t)random_device(); }
	template<> inline constexpr std::uint32_t random<std::uint32_t>()
		{ return random_device(); }
	template<> inline constexpr std::uint64_t random<std::uint64_t>() {
		return (std::uint64_t(random_device()) << 32)
			| std::uint64_t(random_device());
	}
	template<> inline constexpr std::int8_t random<std::int8_t>()
		{ return random<std::uint8_t>(); }
	template<> inline constexpr std::int16_t random<std::int16_t>()
		{ return random<std::uint16_t>(); }
	template<> inline constexpr std::int32_t random<std::int32_t>()
		{ return random<std::uint32_t>(); }
	template<> inline constexpr std::int64_t random<std::int64_t>()
		{ return random<std::uint64_t>(); }

	inline constexpr std::uint64_t now() {
#ifdef __RL_FULL_FEATURES
		if constexpr(std::chrono::high_resolution_clock::is_steady)
			return std::chrono::duration_cast<std::chrono::nanoseconds>(
				std::chrono::high_resolution_clock::now().time_since_epoch()
			).count();
		else
			return std::chrono::duration_cast<std::chrono::nanoseconds>(
				std::chrono::steady_clock::now().time_since_epoch()
			).count();
#else
		return 0;
#endif
	}

	inline constexpr std::uint64_t cpu_ctr(void) {
		std::uint32_t low, high;
		asm volatile("rdtsc": "=a"(low), "=d"(high) : : /*"ecx",*/ "memory");
		//asm volatile("rdtscp": "=a"(low), "=d"(high) : : "ecx", "memory");
		//asm volatile("lfence" : : : "memory");
		return std::uint64_t(low) + (std::uint64_t(high) << 32);
	}

	class Where: public Tuple<char const*, unsigned, unsigned> {
	public:
		Where() = default;
		constexpr Where(default_init_t):
			Where(nullptr, 0, 0)
			{}
		Where(char const * file, unsigned line, unsigned column):
			Tuple(createTuple, file, line, column)
			{}
		Where(char const * file):
			Tuple(createTuple, file, 0, 0)
			{}
		Where(nullptr_t):
			Tuple(createTuple, nullptr, 0, 0)
			{}
		Where(bare_init_t) {}

		Where(Where const&cpy): Tuple(cpy)
			{}
		Where(Where &&mv): Tuple((Where&&)mv)
			{}

		constexpr operator bool() const { return std::get<0>(*this) != nullptr; }

		void __rl_swap(Where & rhs)
		{
			__rl::swap(std::get<0>(*this), std::get<0>(rhs));
			__rl::swap(std::get<1>(*this), std::get<1>(rhs));
			__rl::swap(std::get<2>(*this), std::get<2>(rhs));
		}
	};
}
#define __rl_assert_stringify_code(code...) #code
#define __rl_assert(expr, code, file, line, col) do { \
	if(!(expr)) \
		throw file ":" #line ":" #col ": assertion failed: '" __rl_assert_stringify_code code "'"; \
} while(0)
#define __rl_static_assert(expr, code, file, line, col) static_assert(expr, __rl_assert_stringify_code code)


namespace __rl {
	inline constexpr Tuple<::uint64_t, ::uint64_t> long_mul_u64(
		::uint64_t lhs, ::uint64_t rhs)
	{
		unsigned __int128 result = (unsigned __int128)lhs * rhs;
		::uint64_t low = result;
		::uint64_t high = result >> 64;

		return Tuple<::uint64_t, ::uint64_t>(low, high);
	}

	inline constexpr Tuple<::uint64_t, ::uint64_t> long_div_u64(
		::uint64_t lhs_hi, ::uint64_t lhs_lo, ::uint64_t rhs)
	{
		unsigned __int128 a = (((unsigned __int128)lhs_hi << 64) | lhs_lo);
		::uint64_t q = a / rhs;
		::uint64_t r = a % rhs;
		return Tuple<::uint64_t, ::uint64_t>(q, r);
	}

	inline constexpr Tuple<::uint64_t, ::uint64_t> long_add_u64(
		::uint64_t lhs, ::uint64_t rhs)
	{
		unsigned __int128 result = (unsigned __int128)lhs + rhs;
		::uint64_t low = result;
		::uint64_t high = result >> 64;

		return Tuple<::uint64_t, ::uint64_t>(low, high);
	}
}

namespace __rl {
	void set_thread_affinity(uint64_t mask) {
		cpu_set_t set;
		mask &= ((uint64_t)1 << THREAD_COUNT) -1;
		if(!mask) mask = -1;
		mask &= ((uint64_t)1 << THREAD_COUNT) -1;

		CPU_ZERO(&set);
		for(int i = 0; i < 64; i++)
			if((mask >> i) & 1)
				CPU_SET(i, &set);

		sched_setaffinity(0, sizeof(cpu_set_t), &set);
	}

	uint64_t get_thread_affinity() {
		cpu_set_t set;

		sched_getaffinity(0, sizeof(cpu_set_t), &set);
		uint64_t mask = 0;
		for(unsigned i = 0; i < THREAD_COUNT; i++)
			mask |= (uint64_t)CPU_ISSET(i, &set) << i;

		return mask;
	}
}

// Helpers for TEST.

#define __RL_TEST(name) __RL_TEST_IMPL(name, __COUNTER__)
#define __RL_TEST_IMPL_PASTE(a,b) a##b
#define __RL_TEST_IMPL(name, counter) \
void __RL_TEST_IMPL_PASTE(__rl_test_, counter)(); \
	int __RL_TEST_IMPL_PASTE(_, counter) = \
		::__rl::test::detail::test(name, &__RL_TEST_IMPL_PASTE(__rl_test_, counter), ::__rl::Where(__FILE__, __LINE__, 1)); \
	void __RL_TEST_IMPL_PASTE(__rl_test_, counter)()

namespace __rl::test
{
	namespace detail {
		int successes = 0;
		int failures = 0;

		extern "C" void * stderr;
		extern "C" int fprintf(void * file, char const * fmt, ...);
	}

	void status(int &successes, int &failures)
	{
		successes = detail::successes;
		failures = detail::failures;
	}

	namespace detail
	{
		int test(char const * name, void (*test_fn)(), Where where)
		{
			try {
				test_fn();
				++detail::successes;
				return 1;
			} catch(char const * e)
			{
				fprintf(stderr, "%s:%d: test \"%s\": FAILURE\n%s\n",
					std::get<0>(where),
					std::get<1>(where),
					name,
					e);
			} catch(Tuple<Where, char const*> e) {
				fprintf(stderr, "%s:%d: test \"%s\": FAILURE\n%s:%d:%d: %s\n",
					std::get<0>(where),
					std::get<1>(where),
					name,
					std::get<0>(std::get<0>(e)),
					std::get<1>(std::get<0>(e)),
					std::get<2>(std::get<0>(e)),
					std::get<1>(e));
			} catch (Tuple<Where, BoundedRangePtr<char const>> e) {
				fprintf(stderr, "%s:%d: test \"%s\": FAILURE\n%s:%d:%d: %.*s\n",
					std::get<0>(where),
					std::get<1>(where),
					name,
					std::get<0>(std::get<0>(e)),
					std::get<1>(std::get<0>(e)),
					std::get<2>(std::get<0>(e)),
					std::get<1>(e).__rl_count(),
					(char const *)std::get<1>(e));
			} catch (Tuple<BoundedRangePtr<char const>, char const *> e) {
				fprintf(stderr, "%s:%d: test \"%s\": FAILURE: %.*s (%s)\n",
					std::get<0>(where),
					std::get<1>(where),
					name,
					std::get<0>(e).__rl_count(),
					(char const *)std::get<0>(e),
					std::get<1>(e));
			} catch (Tuple<Where> e) {
				fprintf(stderr, "%s:%d: FAILURE \"%s\":\n%s:%d:%d: %*.s\n",
					std::get<0>(where),
					std::get<1>(where),
					name,
					std::get<0>(std::get<0>(e)),
					std::get<1>(std::get<0>(e)),
					std::get<2>(std::get<0>(e)));
			} catch(voidthrow_t e) {
				fprintf(stderr, "%s:%d, FAILURE \"%s\": (void exception)\n",
					std::get<0>(where),
					std::get<1>(where),
					name);
			}
			++detail::failures;
			return 0;
		}
	}
}

namespace __rl
{
	template<class T, ::size_t kSize>
	constexpr size_t  count(T (&)[kSize]) { return kSize; }

	template<class T>
	constexpr auto count(T &&v) -> decltype(v.__rl_count()) { return v.__rl_count(); }

	inline constexpr void const * real_addr(char const&v) { return &v; }
	inline constexpr void const * real_addr(signed const&v) { return &v; }
	inline constexpr void const * real_addr(unsigned const&v) { return &v; }
	inline constexpr void const * real_addr(signed short const&v) { return &v; }
	inline constexpr void const * real_addr(unsigned short const&v) { return &v; }
	inline constexpr void const * real_addr(signed long const&v) { return &v; }
	inline constexpr void const * real_addr(unsigned long const&v) { return &v; }
	inline constexpr void const * real_addr(signed char const&v) { return &v; }
	inline constexpr void const * real_addr(unsigned char const&v) { return &v; }
	inline constexpr void const * real_addr(float const&v) { return &v; }
	inline constexpr void const * real_addr(double const&v) { return &v; }

	template<class T> inline constexpr void const * real_addr(T * const& v) { return &v; }
	template<class T> inline constexpr void const * real_addr(T * &v) { return &v; }
	template<class T> inline constexpr void const * real_addr(T const* const& v) { return &v; }
	template<class T> inline constexpr void const * real_addr(T const* & v) { return &v; }
	template<class T> inline constexpr void const * real_addr(T const&v)
	{
		return v.__rl_get_derived(static_cast<T::__rl_identifier const *>(nullptr));
	}



	inline constexpr size_t real_sizeof(char const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(signed const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(unsigned const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(signed short const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(unsigned short const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(signed long const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(unsigned long const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(signed char const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(unsigned char const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(float const&v) { return sizeof(v); }
	inline constexpr size_t real_sizeof(double const&v) { return sizeof(v); }

	template<class T> requires requires{ requires(std::is_empty_v<T>); }
	constexpr size_t real_sizeof(T const& v) { return 0; }

	template<class T> constexpr std::size_t __rl_t_sizeof =
		std::is_empty_v<T> ? 0 : sizeof(T);

	template<class T> inline constexpr size_t real_sizeof(T * const& v) { return sizeof(v); }
	template<class T> inline constexpr size_t real_sizeof(T * &v) { return sizeof(v); }
	template<class T, size_t n> inline constexpr size_t real_sizeof(array<T, n> const& x) { return sizeof(x); }
	template<class T> inline constexpr unsigned real_sizeof(T const&v) { return v.__rl_real_sizeof(static_cast<T::__rl_identifier const *>(nullptr)); }


#if PRINT_VCTORS
	inline constexpr void copy_rtti(char const&v, void *) { }
	inline constexpr void copy_rtti(signed const&v, void *) { }
	inline constexpr void copy_rtti(unsigned const&v, void *) { }
	inline constexpr void copy_rtti(signed short const&v, void *) { }
	inline constexpr void copy_rtti(unsigned short const&v, void *) { }
	inline constexpr void copy_rtti(signed long const&v, void *) { }
	inline constexpr void copy_rtti(unsigned long const&v, void *) { }
	inline constexpr void copy_rtti(signed char const&v, void *) { }
	inline constexpr void copy_rtti(unsigned char const&v, void *) { }
	inline constexpr void copy_rtti(float const&v, void *) { }
	inline constexpr void copy_rtti(double const&v, void *) { }

	template<class T> inline constexpr void copy_rtti(T * const& v, void *) { }
	template<class T> inline constexpr void copy_rtti(T * &v, void *) { }
	template<class T> inline constexpr void copy_rtti(T const&v, void * copy) { return v.__rl_copy_rtti(static_cast<T::__rl_identifier const *>(nullptr), copy); }
#endif


	template<class T>
	concept HasCustomValueOf = requires(T x) { x.__rl_value_of(); };

	template<class T, bool = HasCustomValueOf<T>>
	struct value_of_t { };

	template<class T>
	struct value_of_t<T, true> {
		typedef typename value_of_t<
			decltype(std::declval<T>().__rl_value_of())
		>::type type;
	};

	template<class T>
	struct value_of_t<T, false> {
		typedef T type;
	};

	template<class T>
	concept is_plain = std::is_same_v<T, std::decay_t<T>>;
	template<class T>
	concept is_plain_value_of = is_plain<decltype(std::declval<T&&>().__rl_value_of())>;

	template<bool decay, class T>
	using decay_if_t = std::conditional_t<decay, std::decay_t<T>, T>;

	template<class T, bool decay = false>
	decay_if_t<
		!HasCustomValueOf<T> && decay,
		typename value_of_t<T&&>::type
	> value_of(T &&v)
	{
		if constexpr(HasCustomValueOf<T>)
		{
			return value_of<decltype(v.__rl_value_of()), is_plain_value_of<T>>(v.__rl_value_of());
		} else {
			return std::forward<T>(v);
		}
	}

	template<class T, class U>
	inline constexpr T __rl_dynamic_cast(U *v) {
		if constexpr(std::is_polymorphic<U>() || std::is_convertible<U*, T>())
			return dynamic_cast<T>(v);
		else
			return nullptr;
	}
	template<class T, class U>
	inline constexpr T __rl_dynamic_cast(U &v) {
		return dynamic_cast<T>(v);
	}

	template<class T>
	struct TypeNumber { enum { value = T::__rl_type_number_v }; };

	template<> struct TypeNumber<uint8_t> { enum { value = 1 }; };
	template<> struct TypeNumber<int8_t> { enum { value = 2 }; };
	template<> struct TypeNumber<uint16_t> { enum { value = 3 }; };
	template<> struct TypeNumber<int16_t> { enum { value = 4 }; };
	template<> struct TypeNumber<uint32_t> { enum { value = 5 }; };
	template<> struct TypeNumber<int32_t> { enum { value = 6 }; };
	template<> struct TypeNumber<uint64_t> { enum { value = 7 }; };
	template<> struct TypeNumber<int64_t> { enum { value = 8 }; };
	template<> struct TypeNumber<float> { enum { value = 9 }; };
	template<> struct TypeNumber<double> { enum { value = 10 }; };
	template<> struct TypeNumber<long double> { enum { value = 11 }; };
	template<> struct TypeNumber<nullptr_t> { enum { value = 12 }; };
	template<> struct TypeNumber<bool> { enum { value = 13 }; };

	enum { last_native_type_number = 13 };

	template<class T>
	constexpr unsigned type_number() { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T const&) { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T &) { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T const*) { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T *) { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T const&&) { return TypeNumber<T>::value; }
	template<class T> constexpr unsigned type_number(T &&) { return TypeNumber<T>::value; }

	template<class T>
	inline constexpr unsigned deriving_type_number(T const& type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type.__rl_type_number(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_number<T>();
	}

	template<class T>
	inline constexpr unsigned deriving_type_number(T const * type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type->__rl_type_number(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_number<T>();
	}

	template<class T>
	inline constexpr unsigned deriving_type_number(T * type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type->__rl_type_number(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_number<T>();
	}

	template<class T> struct TypeName
	{
		static constexpr char const * value = T::__rl_type_name_v;
	};

	template<> struct TypeName<char> { static constexpr char const * value = "CHAR"; };
	template<> struct TypeName<uint8_t> { static constexpr char const * value = "U1"; };
	template<> struct TypeName<int8_t> { static constexpr char const * value = "S1"; };
	template<> struct TypeName<uint16_t> { static constexpr char const * value = "U2"; };
	template<> struct TypeName<int16_t> { static constexpr char const * value = "S2"; };
	template<> struct TypeName<uint32_t> { static constexpr char const * value = "U4"; };
	template<> struct TypeName<int32_t> { static constexpr char const * value = "S4"; };
	template<> struct TypeName<uint64_t> { static constexpr char const * value = "U8"; };
	template<> struct TypeName<int64_t> { static constexpr char const * value = "S8"; };
	template<> struct TypeName<float> { static constexpr char const * value = "SINGLE"; };
	template<> struct TypeName<double> { static constexpr char const * value = "DOUBLE"; };
	template<> struct TypeName<long double> { static constexpr char const * value = "QUADRUPLE"; };
	template<> struct TypeName<nullptr_t> { static constexpr char const * value = "NULL"; };
	template<> struct TypeName<bool> { static constexpr char const * value = "BOOL"; };

	template<class T>
	constexpr char const * type_name() { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T const&) { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T &) { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T const*) { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T *) { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T const&&) { return TypeName<T>::value; }
	template<class T> constexpr char const * type_name(T &&) { return TypeName<T>::value; }

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit(Fn &&fn, Obj &&obj, Args &&... args) requires requires {
		obj.__rl_visit(std::forward<Fn>(fn), std::forward<Args>(args)...);
	}
	{
		obj.__rl_visit(std::forward<Fn>(fn), std::forward<Args>(args)...);
		return std::forward<Fn>(fn);
	}

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit(Fn &&fn, Obj &&obj, Args &&... args)
	{
		throw __rl::Tuple<char const*, char const*>(createTuple,
			"VISIT invalid", ::__rl::type_name(obj));
	}

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit_reflect(Fn &&fn, Obj &&obj, Args &&... args) requires requires {
		obj.__rl_visit_reflect(std::forward<Fn>(fn), std::forward<Args>(args)...);
	}
	{
		obj.__rl_visit_reflect(std::forward<Fn>(fn), std::forward<Args>(args)...);
		return std::forward<Fn>(fn);
	}

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit_unbox(Fn &&fn, Obj &&obj, Args &&... args) requires requires {
		obj.__rl_unbox(std::forward<Fn>(fn), std::forward<Args>(args)...);
	}
	{
		obj.__rl_unbox(std::forward<Fn>(fn), std::forward<Args>(args)...);
		return (Fn &&)fn;
	}

	template<class Fn, class Obj, class ...Args>
	inline constexpr Fn &&visit_reflect(Fn &&fn, Obj &&obj, Args &&... args)
	{
		throw __rl::mk_tuple("VISIT* invalid", ::__rl::type_name(obj));
	}

	template<class T>
	inline constexpr char const * deriving_type_name(T const& type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type.__rl_type_name(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_name<T>();
	}

	template<class T>
	inline constexpr char const * deriving_type_name(T const * type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type->__rl_type_name(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_name<T>();
	}

	template<class T>
	inline constexpr char const * deriving_type_name(T * type)
	{
		if constexpr(std::is_polymorphic<T>())
			return type->__rl_type_name(static_cast<T::__rl_identifier const *>(nullptr));
		else
			return type_name<T>();
	}

	template<class T>
	class AutoDynCastable
	{
		T cast;
	public:
		AutoDynCastable(T cast): cast((T)cast)
		{}

		AutoDynCastable(AutoDynCastable &&) = delete;
		AutoDynCastable(AutoDynCastable const&) = delete;

		template<class U>
		constexpr operator U &() const requires requires(T v){
			dynamic_cast<U &>((T)v);
			requires(!std::is_rvalue_reference_v<T>);
		} {
			return dynamic_cast<U &>((T)cast);
		}

		template<class U>
		constexpr operator U const&() const requires requires(T v){
			dynamic_cast<U const&>((T)v);
			requires(!std::is_rvalue_reference_v<T>);
		} {
			return dynamic_cast<U const&>((T)cast);
		}

		template<class U>
		constexpr operator U &&() const requires requires(T v){
			dynamic_cast<U &&>((T)v);
			requires(std::is_rvalue_reference_v<T>);
		} {
			return dynamic_cast<U &&>((T)cast);
		}

		template<class U>
		constexpr operator U const&&() const requires requires(T v){
			dynamic_cast<U const&&>((T)v);
			requires(std::is_rvalue_reference_v<T>);
		} {
			return dynamic_cast<U const&&>((T)cast);
		}

		template<class U>
		constexpr operator U *() const requires requires(T v){
			dynamic_cast<U *>((T)v);
		} {
			return dynamic_cast<U *>((T)cast);
		}

		template<class U>
		constexpr operator U const*() const requires requires(T v){
			dynamic_cast<U const*>((T)v);
		} {
			return dynamic_cast<U const*>((T)cast);
		}
	};


	class Raw {
	private:
		Raw() = delete;
		~Raw() = delete;
		std::uint8_t byte; // make sure the type is sized 1 and not eliminated as empty, even if it's probably not needed.
	public:
		inline constexpr void operator=(std::uint8_t x) & {
			*reinterpret_cast<std::uint8_t *>(this) = x;
		}

		inline constexpr void operator=(std::uint16_t x) & {
			*reinterpret_cast<std::uint16_t *>(this) = x;
		}

		inline constexpr void operator=(std::uint32_t x) & {
			*reinterpret_cast<std::uint32_t *>(this) = x;
		}

		inline constexpr void operator=(std::uint64_t x) & {
			*reinterpret_cast<std::uint64_t *>(this) = x;
		}

		inline constexpr void operator=(std::uint8_t x) volatile & {
			*reinterpret_cast<std::uint8_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::uint16_t x) volatile & {
			*reinterpret_cast<std::uint16_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::uint32_t x) volatile & {
			*reinterpret_cast<std::uint32_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::uint64_t x) volatile & {
			*reinterpret_cast<std::uint64_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::int8_t x) & {
			*reinterpret_cast<std::int8_t *>(this) = x;
		}

		inline constexpr void operator=(std::int16_t x) & {
			*reinterpret_cast<std::int16_t *>(this) = x;
		}

		inline constexpr void operator=(std::int32_t x) & {
			*reinterpret_cast<std::int32_t *>(this) = x;
		}

		inline constexpr void operator=(std::int64_t x) & {
			*reinterpret_cast<std::int64_t *>(this) = x;
		}

		inline constexpr void operator=(std::int8_t x) volatile & {
			*reinterpret_cast<std::uint8_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::int16_t x) volatile & {
			*reinterpret_cast<std::int16_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::int32_t x) volatile & {
			*reinterpret_cast<std::int32_t volatile *>(this) = x;
		}

		inline constexpr void operator=(std::int64_t x) volatile & {
			*reinterpret_cast<std::int64_t volatile *>(this) = x;
		}

		// ----

		inline constexpr operator std::uint8_t const&() const& {
			return *reinterpret_cast<std::uint8_t const*>(this);
		}
		inline constexpr operator std::uint16_t const&() const& {
			return *reinterpret_cast<std::uint16_t const*>(this);
		}
		inline constexpr operator std::uint32_t const&() const& {
			return *reinterpret_cast<std::uint32_t const*>(this);
		}
		inline constexpr operator std::uint64_t const&() const& {
			return *reinterpret_cast<std::uint64_t const*>(this);
		}

		inline constexpr operator std::uint8_t const volatile&() volatile const & {
			return *reinterpret_cast<std::uint8_t const volatile *>(this);
		}
		inline constexpr operator std::uint16_t const volatile&() volatile const & {
			return *reinterpret_cast<std::uint16_t const volatile *>(this);
		}
		inline constexpr operator std::uint32_t const volatile&() volatile const & {
			return *reinterpret_cast<std::uint32_t const volatile *>(this);
		}
		inline constexpr operator std::uint64_t const volatile&() volatile const & {
			return *reinterpret_cast<std::uint64_t const volatile *>(this);
		}
	};

	template<class T>
	[[nodiscard]] AutoDynCastable<T&&> auto_dyn_cast(T &&v) { return (T&&)v; }
}

// Declare special size types.
#define UM ::uintptr_t
#define SM ::intptr_t
#define BOOL bool
#define CHAR char
#define UCHAR unsigned char
#define INT int
#define UINT unsigned
#define SINGLE float
#define DOUBLE double
#define U1 ::uint8_t
#define U2 ::uint16_t
#define U4 ::uint32_t
#define U8 ::uint64_t
#define S1 ::int8_t
#define S2 ::int16_t
#define S4 ::int32_t
#define S8 ::int64_t

#define RAW ::__rl::Raw

#define ALIGNOF alignof

#define TRUE true
#define FALSE false

#define IOTA (__rl_range_it())
#define IT (*__rl_range_it)
#define ITER __rl_range_it
#define RANGE (__rl_range_it_o)
#define MEGA 1000000
#define MI   1048576
#define KILO 1000
#define KI   1024
#define GIGA 1000000000ll
#define GI   1073741824ll

// These have to be defined at compile time, instead of being hardcoded.
#define SIMD 16
#define CACHELINE 64
#define PAGE 4096
#define CPU_TICK_RATE 2800000000ll

#define LONGMUL ::__rl::long_mul_u64
#define LONGADD ::__rl::long_add_u64
#define LONGDIV ::__rl::long_div_u64


typedef ::nullptr_t NULL_t;
const NULL_t __rlc_NULL{};

#define __rl_unnamed __rl_unnamed_impl(__COUNTER__)
#define __rl_unnamed_impl(x) __rl_unnamed_paste(x)
#define __rl_unnamed_paste(x) __rl_unnamed_ ## x

#define __rl_do_while_loop(postloopstmt) \
	__rl_do_while_loop_impl(postloopstmt, __COUNTER__)

#define __rl_do_while_loop_impl_paste(a, b) a##b

#define __rl_do_while_loop_impl(postloopstmt, counter) \
	goto __rl_do_while_loop_impl_paste(__rlc_skip_,counter); \
	do { \
		postloopstmt; \
	__rl_do_while_loop_impl_paste(__rlc_skip_,counter):


#define __cpp_std std

// Generated code starts here.
