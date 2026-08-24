#pragma once

#include <chrono>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>

// user-facing pipeline steps and progress (--verbose / -v)
class Verbose
{
public:
	static Verbose& get()
	{
		static Verbose instance;
		return instance;
	}

	void setEnabled(bool enabled) { bEnabled = enabled; }
	[[nodiscard]] bool isEnabled() const { return bEnabled; }

	// print a named pipeline step (no result payload)
	void step(std::string_view name)
	{
		if (!bEnabled) return;
		closeProgressLine();
		finishCurrentStep();
		currentStepName.assign(name);
		currentStepStart = std::chrono::steady_clock::now();
		std::cerr << "==> " << name << "...\n";
	}

	// print duration of the current step, if any
	void end()
	{
		if (!bEnabled) return;
		closeProgressLine();
		finishCurrentStep();
	}

	// live current/total progress for a named pipeline step
	class Tracker
	{
	public:
		Tracker(std::string_view stepLabel, size_t stepTotal, std::string_view stepUnit) :
			label(stepLabel),
			total(stepTotal),
			unit(stepUnit),
			bActive(Verbose::get().isEnabled()),
			startedAt(std::chrono::steady_clock::now())
		{
			Verbose::get().finishCurrentStep();
			if (!bActive) return;
			if (total == 0)
			{
				std::cerr << "==> " << label << "...\n";
				bActive = false;
			}
		}

		Tracker(const Tracker&) = delete;
		Tracker& operator=(const Tracker&) = delete;
		Tracker(Tracker&&) = delete;
		Tracker& operator=(Tracker&&) = delete;

		~Tracker()
		{
			if (bActive) write(true);
		}

		void tick() { tick(current + 1); }

		void tick(size_t newValue)
		{
			current = newValue;
			if (!bActive) return;
			if (!shouldRefresh()) return;
			write(false);
		}

	private:
		std::string label;
		size_t current = 0;
		size_t total = 0;
		std::string unit;
		bool bActive = false;
		std::chrono::steady_clock::time_point lastWrite;
		std::chrono::steady_clock::time_point startedAt;

		[[nodiscard]] bool shouldRefresh()
		{
			const auto now = std::chrono::steady_clock::now();
			static constexpr auto REFRESH_INTERVAL = std::chrono::milliseconds(50);
			if (now - lastWrite < REFRESH_INTERVAL) return false;
			lastWrite = now;
			return true;
		}

		void write(bool bFinal)
		{
			std::cerr << '\r' << "==> " << label << ": " << current << '/' << total << ' ' << unit << "    ";
			if (bFinal)
			{
				std::cerr << '(';
				Verbose::writeDuration(startedAt);
				std::cerr << ")\n";
				Verbose::get().bProgressLineOpen = false;
			}
			else
			{
				std::cerr << std::flush;
				Verbose::get().bProgressLineOpen = true;
			}
		}
	};

	Verbose(const Verbose&) = delete;
	Verbose& operator=(const Verbose&) = delete;
	Verbose(Verbose&&) = delete;
	Verbose& operator=(Verbose&&) = delete;
	~Verbose() = default;

private:
	Verbose() = default;

	void closeProgressLine()
	{
		if (!bProgressLineOpen) return;
		std::cerr << '\n';
		bProgressLineOpen = false;
	}

	void finishCurrentStep()
	{
		if (currentStepName.empty()) return;
		std::cerr << "==> " << currentStepName << ": ";
		writeDuration(currentStepStart);
		std::cerr << '\n';
		currentStepName.clear();
	}

	static void writeDuration(std::chrono::steady_clock::time_point startedAt)
	{
		const auto ms
			= std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startedAt).count();
		if (ms < 1000) std::cerr << ms << "ms";
		else std::cerr << (ms / 1000) << '.' << ((ms % 1000) / 100) << 's';
	}

	bool bEnabled = false;
	bool bProgressLineOpen = false;
	std::string currentStepName;
	std::chrono::steady_clock::time_point currentStepStart;
};
