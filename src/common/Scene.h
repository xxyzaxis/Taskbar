#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace app
{
	enum SceneStyle { SceneOff, ScenePlanet, SceneSaturn, SceneSolar, SceneGlobe, SceneGalaxy, SceneAtom, SceneCarousel, SceneHelix, SceneCount };

	struct ScenePoint
	{
		double X = 0;
		double Y = 0;
		double Z = 0;
	};

	struct SceneOrbit
	{
		double Radius = 1;
		double Lean = 0;
		double Roll = 0;
		double Shift = 0;
		double Pace = 1;
		int Slots = 0;
	};

	inline const wchar_t* SceneName(int style)
	{
		static const wchar_t* names[] = { L"Off", L"Planet", L"Saturn", L"Solar system", L"Globe", L"Galaxy", L"Atom", L"Carousel", L"Helix" };
		return names[style];
	}

	inline double SceneBody(int style)
	{
		static const double sizes[] = { 0, .4, .36, .17, .78, .13, .12, 0, 0 };
		return sizes[style];
	}

	inline ScenePoint SceneTurn(double radius, double angle, double lean, double roll)
	{
		double x = radius * std::cos(angle);
		double depth = radius * std::sin(angle);
		double y = depth * std::sin(lean);
		double z = depth * std::cos(lean);
		return { x * std::cos(roll) - y * std::sin(roll), x * std::sin(roll) + y * std::cos(roll), z };
	}

	inline double SceneReach(int style)
	{
		static const double sizes[] = { 1, 1.42, 1.45, 1.45, 1, 1.48, 1.05, 1.45, 1.55 };
		return sizes[style];
	}

	inline double SceneFit(double lean, double roll, double most)
	{
		return std::min(most, 1.02 / std::hypot(std::sin(lean) * std::cos(roll), std::sin(roll)));
	}

	inline int SceneRows(int count)
	{
		return std::max(2, int(std::lround(std::sqrt(count * .6))));
	}

	inline double SceneLean(int count, double tilt)
	{
		double step = 3.14159265 / SceneRows(count) / 2;
		double lean = std::max(0.0, std::min(1.4, tilt * 3.14159265 / 180));
		return count < 20 ? std::max(.25, lean) : (std::floor(lean / step) + .5) * step;
	}

	inline SceneOrbit SceneMesh(double lean, double spread, int slots, bool isClosed)
	{
		double gap = 6.2831853 / slots;
		double best = 1e9;
		SceneOrbit mesh;
		for (int step = -20; step <= 20; step++)
		{
			double angle = lean + step * .01;
			double first = 2 * std::atan(std::tan(spread / 2) / std::sin(angle));
			double second = 3.14159265 - 2 * std::atan(1 / (std::tan(spread / 2) * std::sin(angle)));
			double middle = first + gap / 2 + std::remainder(second - first, gap) / 2;
			for (int turn = 0; turn < (isClosed ? 3 : 1); turn++)
			{
				double shift = isClosed ? (3.14159265 + gap * turn) / 3 : middle;
				double miss = std::max(std::abs(std::remainder(first + gap / 2 - shift, gap)), std::abs(std::remainder(second + gap / 2 - shift, gap)));
				double cost = miss / gap + std::abs(step) * .01;
				if (cost >= best)
					continue;
				best = cost;
				mesh.Lean = angle;
				mesh.Shift = -shift;
			}
		}
		return mesh;
	}

	inline std::vector<SceneOrbit> SceneOrbits(int style, int count, double tilt)
	{
		double part = std::max(0.0, std::min(1.0, tilt / 80));
		std::vector<SceneOrbit> orbits;
		if (count < 1)
			return orbits;

		auto spread = [&](int rings, double low, double high, double lean, double roll, double slope)
		{
			double total = rings * (low + high) / 2;
			double sum = 0;
			int used = 0;
			for (int ring = 0; ring < rings; ring++)
			{
				double radius = rings > 1 ? low + (high - low) * ring / (rings - 1) : high;
				sum += rings > 1 ? radius : total;
				int end = ring + 1 == rings ? count : std::max(used + 1, int(std::lround(count * sum / total)));
				orbits.push_back({ radius, lean, roll, ring * 2.4, std::pow(.8 / radius, slope), end - used });
				used = end;
			}
		};

		if (style == ScenePlanet)
		{
			double lean = .5 + .4 * part;
			if (count < 9)
			{
				orbits.push_back({ SceneFit(lean, -.25, 1.1), lean, -.25, 0, .9, count });
				return orbits;
			}
			bool isDouble = count > 32;
			double outer = SceneFit(lean + .1, .32, isDouble ? 1.45 : 1 + count * .01);
			double inner = std::max(.7, outer * std::sin(lean) * .95);
			int small = isDouble ? int(std::lround(count * inner / (outer + inner) / 2)) : 0;
			int large = (count - 2 * small + 1) / 2;
			for (int pair = 0; pair < (isDouble ? 2 : 1); pair++)
			{
				int slots = pair ? small : large;
				auto mesh = SceneMesh(lean, .64, slots, false);
				for (int side = 0; side < 2; side++)
					orbits.push_back({ pair ? inner : outer, mesh.Lean, side ? .32 : -.32, side * mesh.Shift, pair ? 1.1 : .8, slots });
			}
		}
		else if (style == SceneSaturn)
		{
			double lean = .42 + .75 * part;
			double outer = SceneFit(lean, -.16, .95 + .5 * std::min(1.0, count / 40.0));
			double best = -1;
			int rings = 1;
			for (int tried = 1; tried <= 6; tried++)
			{
				double around = 6.2831853 * (tried > 1 ? tried * (.62 + outer) / 2 : outer) / count;
				double room = std::min(.42, std::min(tried > 1 ? (outer - .62) / (tried - 1) : 9, around));
				if (room > best + .001)
				{
					best = room;
					rings = tried;
				}
			}
			spread(rings, .62, outer, lean, -.16, .7);
		}
		else if (style == SceneSolar)
		{
			double lean = .5 + .6 * part;
			spread(count < 6 ? count : count < 40 ? 6 : 5, .36, SceneFit(lean, 0, 1.45), lean, 0, 1.2);
		}
		else if (style == SceneAtom)
		{
			int slots = (count + 2) / 3;
			auto mesh = SceneMesh(.42 + .2 * part, 1.0471976, slots, true);
			for (int ring = 0; ring < 3; ring++)
				orbits.push_back({ SceneFit(mesh.Lean, 1.0471976, 1.05), mesh.Lean, 1.0471976 * ring, ring * mesh.Shift, 1, slots });
		}
		else if (style == SceneCarousel)
		{
			int rings = count < 15 ? 1 : count < 31 ? 2 : count < 55 ? 3 : 4;
			double slope = .14 + .32 * part;
			double radius = rings > 1 ? 1.45 : 1.1;
			for (int ring = 0; ring < rings; ring++)
			{
				int slots = count / rings + (ring < count % rings);
				orbits.push_back({ radius, std::asin(slope), 0, 3.14159265 * ring / slots, 1, slots });
			}
		}
		return orbits;
	}

	inline std::vector<ScenePoint> ScenePlace(int style, int count, double time, double tilt)
	{
		std::vector<ScenePoint> points(count);
		auto orbits = SceneOrbits(style, count, tilt);
		if (!orbits.empty())
		{
			double gap = 0;
			if (style == SceneCarousel && orbits.size() > 1)
			{
				double tall = 2 * orbits[0].Radius * std::sin(orbits[0].Lean);
				double most = (2.04 - tall) / (orbits.size() - 1);
				gap = tall + .08;
				for (double part = 1.55; gap > most; part++)
					gap = tall / part;
			}

			int used = 0;
			for (size_t ring = 0; ring < orbits.size(); ring++)
			{
				const auto& orbit = orbits[ring];
				int left = int(orbits.size() - ring);
				int size = std::min(orbit.Slots, count - used);
				if (style == SceneAtom)
					size = (count - used + left - 1) / left;
				for (int item = 0; item < size; item++)
				{
					auto point = SceneTurn(orbit.Radius, 6.2831853 * item / orbit.Slots + orbit.Shift + time * orbit.Pace, orbit.Lean, orbit.Roll);
					if (style == SceneCarousel)
						point.Y += (ring - (orbits.size() - 1) / 2.0) * gap;
					points[used + item] = point;
				}
				used += size;
			}
			return points;
		}

		double part = std::max(0.0, std::min(1.0, tilt / 80));
		if (style == SceneGlobe)
		{
			int rows = std::min(count, SceneRows(count));
			double lean = SceneLean(count, tilt);
			double total = 0;
			for (int row = 0; row < rows; row++)
				total += std::sin(3.14159265 * (row + .5) / rows);

			double sum = 0;
			int used = 0;
			for (int row = 0; row < rows; row++)
			{
				double down = 3.14159265 * (row + .5) / rows;
				sum += std::sin(down);
				int end = row + 1 == rows ? count : int(std::lround(count * sum / total));
				for (int item = used; item < end; item++)
				{
					double angle = 6.2831853 * (item - used) / (end - used) + row * 2.4 + time;
					double x = std::sin(down) * std::cos(angle);
					double z = std::sin(down) * std::sin(angle);
					double y = -std::cos(down);
					points[item] = { x, y * std::cos(lean) + z * std::sin(lean), z * std::cos(lean) - y * std::sin(lean) };
				}
				used = end;
			}
		}
		else if (style == SceneGalaxy)
		{
			double full = std::min(1.0, count / 80.0);
			double lean = .62 + .5 * part;
			double outer = SceneFit(lean, -.14, 1.05 + .43 * std::min(1.0, full * 2));
			for (int item = 0; item < count; item++)
			{
				double step = (item / 2 + .5 * (item % 2) + .5) / ((count + 1) / 2);
				double radius = std::sqrt(.09 + (outer * outer - .09) * step);
				double angle = (item % 2) * 3.14159265 + radius / outer * (3 + 7.5 * full) + time * .7;
				points[item] = SceneTurn(radius, angle, lean, -.14);
			}
		}
		else if (style == SceneHelix)
		{
			double full = std::min(1.0, count / 80.0);
			double size = .45 + .27 * full;
			double most = std::asin(1.02 / std::hypot(size, 1.42)) - std::atan(size / 1.42);
			double roll = std::min(most, .1 + .4 * part);
			double shift = count < 40 ? .5 : 0;
			for (int item = 0; item < count; item++)
			{
				double along = (item / 2 + shift * (item % 2)) / std::max(1.0, (count + 1) / 2 - 1 + shift);
				double angle = along * (6 + 7 * full) + time + (item % 2) * 3.14159265;
				double x = (along - .5) * 2.84;
				double y = std::cos(angle) * size;
				points[item] = { x * std::cos(roll) + y * std::sin(roll), y * std::cos(roll) - x * std::sin(roll), std::sin(angle) * size };
			}
		}
		else
			for (int item = 0; item < count; item++)
				points[item] = { count > 1 ? 2.0 * item / (count - 1) - 1 : 0, 0, 0 };
		return points;
	}

	inline double SceneScale(double z)
	{
		return 1 / (1.18 - .34 * std::max(-1.0, std::min(1.0, z)));
	}
}
