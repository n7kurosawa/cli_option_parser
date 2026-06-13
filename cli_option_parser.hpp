/*
Copyright (c) 2026 n.kurosawa

Permission is hereby granted, free of charge, to any person obtaining a copy of this software
and associated documentation files (the “Software”), to deal in the Software without
restriction, including without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

#ifndef CLI_OPTION_PARSER_HPP_INCLUDED_
#define CLI_OPTION_PARSER_HPP_INCLUDED_

#include <cassert>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace cli_option_parser {

namespace utils {

template <typename T>
static inline std::string argname()
{
	if constexpr (std::is_integral<T> { }) {
		return "INT";
	} else if constexpr (std::is_floating_point<T> { }) {
		return "FLOAT";
	} else {
		return "STR";
	}
}

static inline void throw_parse_error(const std::string& s)
{
	throw std::invalid_argument("Conversion failed: '" + s + "'");
}

static inline bool trailing_space(const std::string& s, size_t pos)
{
	for (size_t i = pos; i < s.size(); i++) {
		if (!std::isspace(s[i])) return false;
	}
	return true;
}

static inline bool equals_case_insensitive(std::string_view x, std::string_view y)
{
	if (x.size() != y.size()) {
		return false;
	}
	for (size_t i = 0; i < x.size(); i++) {
		if (std::tolower(x[i]) != std::tolower(y[i])) {
			return false;
		}
	}
	return true;
}

static inline void from_string(std::string& out, const std::string& s)
{
	out = s;
}

static inline void from_string(int& out, const std::string& s)
{
	size_t pos;
	out = std::stoi(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(unsigned int& out, const std::string& s)
{
	size_t pos;
	out = std::stoul(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(long& out, const std::string& s)
{
	size_t pos;
	out = std::stol(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(unsigned long& out, const std::string& s)
{
	size_t pos;
	out = std::stoul(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(long long& out, const std::string& s)
{
	size_t pos;
	out = std::stoll(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(unsigned long long& out, const std::string& s)
{
	size_t pos;
	out = std::stoull(s, &pos, 0);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(float& out, const std::string& s)
{
	size_t pos;
	out = std::stof(s, &pos);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(double& out, const std::string& s)
{
	size_t pos;
	out = std::stod(s, &pos);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(long double& out, const std::string& s)
{
	size_t pos;
	out = std::stold(s, &pos);
	if (!trailing_space(s, pos)) throw_parse_error(s);
}

static inline void from_string(bool& out, const std::string& s)
{
	if (equals_case_insensitive(s, "true")) {
		out = true;
	} else if (equals_case_insensitive(s, "false")) {
		out = false;
	} else {
		throw_parse_error(s);
	}
}
} // namespace utils

class Parser;
typedef std::function<void(const std::string&)> Action;

/// Configurable command-line option. Use the fluent API to set storage, flags,
/// help text, etc. before passing to Parser::add_option().
class Option {
	friend class Parser;

	std::string m_long;
	std::string m_short;
	std::string m_help;
	std::string m_typename;
	Action m_action;
	bool m_flag;
	bool m_required;
	bool m_hidden;

public:
	Option()
	{
		m_action = [&](const std::string&) { };
		m_typename = "VAL";
		m_flag = false;
		m_required = false;
		m_hidden = false;
	}

	Option& action(Action action)
	{
		m_action = action;
		return *this;
	}

	template <typename T>
	Option& store(T& out)
	{
		m_action = [&](const std::string& s) {
			utils::from_string(out, s);
		};
		m_typename = utils::argname<T>();
		return *this;
	}

	template <typename T>
	Option& store(std::optional<T>& out)
	{
		m_action = [&](const std::string& s) {
			T o;
			utils::from_string(o, s);
			out = o;
		};
		m_typename = utils::argname<T>();
		return *this;
	}

	template <typename T>
	Option& store_multi(std::vector<T>& out)
	{
		m_action = [&](const std::string& s) {
			size_t csize = out.size();
			out.resize(csize + 1);
			utils::from_string(out[csize], s);
		};
		m_typename = utils::argname<T>();
		return *this;
	}

	Option& help(const std::string& msg)
	{
		m_help = msg;
		return *this;
	}

	Option& flag(bool mode = true)
	{
		m_flag = mode;
		return *this;
	}

	Option& hidden(bool mode = true)
	{
		m_hidden = mode;
		return *this;
	}

	Option& required(bool mode = true)
	{
		m_required = mode;
		return *this;
	}
};

/// Required positional argument. Use the fluent API to set storage and help text.
class Positional {
	friend class Parser;

	std::string m_name;
	std::string m_help;
	Action m_action;

public:
	Positional(const std::string& name)
		: m_name(name)
	{
		m_action = [&](const std::string&) { };
	}

	Positional& action(Action action)
	{
		m_action = action;
		return *this;
	}

	template <typename T>
	Positional& store(T& out)
	{
		m_action = [&](const std::string& s) {
			utils::from_string(out, s);
		};
		return *this;
	}

	Positional& help(const std::string& msg)
	{
		m_help = msg;
		return *this;
	}
};

/// Catch-all for remaining positional arguments after declared positionals.
/// Use the fluent API to set multi-value storage and help text.
class Rest {
	friend class Parser;

	std::string m_name;
	std::string m_help;
	Action m_action;

public:
	Rest(const std::string& name)
		: m_name(name)
	{
		m_action = [&](const std::string&) { };
	}

	Rest& action(Action action)
	{
		m_action = action;
		return *this;
	}

	template <typename T>
	Rest& store_multi(std::vector<T>& out)
	{
		m_action = [&](const std::string& s) {
			size_t csize = out.size();
			out.resize(csize + 1);
			utils::from_string(out[csize], s);
		};
		return *this;
	}

	Rest& help(const std::string& msg)
	{
		m_help = msg;
		return *this;
	}
};

/// Two-phase command-line option parser. Registers options, positionals, and rest
/// arguments, then parses argv and executes actions in distinct steps.
class Parser {
	std::string m_program;

	std::map<std::string, Option> m_opts;
	std::map<std::string, std::vector<std::string>> m_opt_values;
	std::map<std::string, std::string> m_alias;

	std::vector<Positional> m_positionals;
	std::vector<std::string> m_positional_values;

	std::optional<Rest> m_rest;
	std::vector<std::string> m_rest_values;

	std::vector<std::string> m_categories;
	std::vector<std::set<std::string>> m_by_category;
	size_t m_current_category_index;
	bool m_posix_short;
	bool m_equals_value;

	std::string m_last_error;

	std::string resolve_alias(const std::string& original_key) const
	{
		std::string key = original_key;
		std::set<std::string> visited;
		while (m_alias.count(key) != 0) {
			if (visited.count(key) != 0) {
				throw std::runtime_error("cyclic alias detected: " + original_key);
			}
			visited.insert(key);
			key = m_alias.at(key);
		}
		return key;
	}

	std::string resolve_single_char(char c) const
	{
		return resolve_alias("-" + std::string(1, c));
	}

	void pad_spaces(std::string& inp, size_t width) const
	{
		while (inp.size() < width) {
			inp += ' ';
		}
	}

	void pre_parse_reset()
	{
		m_opt_values.clear();
		m_positional_values.clear();
		m_rest_values.clear();
		m_last_error.clear();
	}

	void process_positional(const std::string& token)
	{
		if (m_positional_values.size() < m_positionals.size()) {
			m_positional_values.push_back(token);
		} else {
			m_rest_values.push_back(token);
		}
	}

	bool try_expand_posix_short(const std::string& token)
	{
		if (!m_posix_short || token.size() <= 2 || token[1] == '-') {
			return false;
		}

		for (size_t i = 1; i < token.size(); ++i) {
			std::string single_opt = resolve_single_char(token[i]);
			if (m_opts.count(single_opt) == 0) {
				throw std::runtime_error("unknown option: -" + std::string(1, token[i]));
			}
			if (!m_opts[single_opt].m_flag) {
				return false;
			}
		}

		for (size_t i = 1; i < token.size(); ++i) {
			std::string single_opt = resolve_single_char(token[i]);
			m_opt_values[single_opt].push_back("true");
		}
		return true;
	}

	void consume_option(const std::string& token, int argc, const char* argv[], int& idx)
	{
		std::string key = token;
		std::string val;
		bool has_equals = false;

		if (m_equals_value) {
			size_t eq = key.find('=');
			if (eq != std::string::npos) {
				val = key.substr(eq + 1);
				key = key.substr(0, eq);
				has_equals = true;
			}
		}

		key = resolve_alias(key);

		if (m_opts.count(key) == 0) {
			throw std::runtime_error("unknown option: " + token);
		}

		if (m_opts[key].m_flag) {
			if (has_equals) {
				throw std::runtime_error("flag option does not take a value: " + token);
			}
			m_opt_values[key].push_back("true");
		} else if (has_equals) {
			m_opt_values[key].push_back(val);
		} else if (idx + 1 < argc) {
			idx++;
			m_opt_values[key].push_back(argv[idx]);
		} else {
			throw std::runtime_error("option has no value: " + token);
		}
	}

	void post_parse_validate() const
	{
		if (m_positional_values.size() < m_positionals.size()) {
			throw std::runtime_error("too few positional arguments");
		}
		if (!(bool)m_rest && m_rest_values.size() > 0) {
			throw std::runtime_error("too many positional arguments: " + m_rest_values[0]);
		}
		for (const auto& p : m_opts) {
			if (p.second.m_required && this->count(p.first) == 0) {
				throw std::runtime_error("required option is missing: " + p.first);
			}
		}
	}

public:
	/// Construct a new Parser with an optional program name.
	Parser(const std::string& program = "")
		: m_program(program)
		, m_posix_short(false)
		, m_equals_value(false)
	{
		set_current_category("");
	}

	/// Generate a formatted help string including usage, categories, and options.
	std::string help(bool show_hidden = false) const
	{
		std::string msg;

		msg += "Usage: " + m_program;

		for (const auto& p : m_opts) {
			if (p.second.m_required) {
				msg += " " + p.first;
				if (!p.second.m_flag) {
					msg += " <" + p.second.m_typename + ">";
				}
			}
		}

		msg += " [<options>...]";

		for (const auto& p : m_positionals) {
			msg += " <" + p.m_name + ">";
		}
		if (m_rest) {
			msg += " [";
			if (!m_rest->m_name.empty()) {
				msg += "<" + m_rest->m_name + ">";
			}
			msg += "...]";
		}
		msg += "\n";

		// calc width_positional /rest
		size_t width_positional = 4; // minimal
		for (const auto& p : m_positionals) {
			width_positional = std::max(width_positional, p.m_name.size() + 2);
		}
		if (m_rest) {
			width_positional = std::max(width_positional, m_rest->m_name.size() + 2);
		}

		for (const auto& p : m_positionals) {
			if (p.m_help.size() > 0) {
				std::string e = "<" + p.m_name + ">";
				pad_spaces(e, width_positional);
				msg += "\n\t";
				msg += e;
				msg += '\t' + p.m_help;
			}
		}
		if (m_rest && m_rest->m_help.size() > 0) {
			std::string e = (m_rest->m_name.empty() ? "..." : "<" + m_rest->m_name + ">");
			pad_spaces(e, width_positional);
			msg += "\n\t";
			msg += e;
			msg += '\t' + m_rest->m_help;
		}
		msg += '\n';

		// calc width
		size_t width = 0;
		for (const auto& opt : m_opts) {
			size_t w = opt.second.m_long.size() + opt.second.m_short.size() + 3;
			width = std::max(w, width);
		}

		assert(m_by_category.size() == m_categories.size());
		for (size_t i = 0; i < m_categories.size(); i++) {
			const auto& cat_name = m_categories[i];
			const auto& cat_keys = m_by_category[i];

			if (!cat_name.empty()) {
				msg += cat_name + ":\n";
			} else {
				msg += "\n";
			}
			for (const auto& key : cat_keys) {
				const auto& opt = m_opts.at(key);
				if (!show_hidden && opt.m_hidden) {
					continue;
				}
				msg += "\t";
				{
					std::string e = opt.m_long;
					if (!opt.m_short.empty()) {
						e += ", " + opt.m_short;
					}

					// printf("%zu %zu\n", key.size(), width);
					pad_spaces(e, width);
					msg += e;
				}
				msg += "\t" + opt.m_help;
				msg += "\n";
			}
		}

		return msg;
	}

	/// Set the current category for subsequently added options.
	Parser& set_current_category(const std::string& category)
	{
		for (size_t i = 0; i < m_categories.size(); i++) {
			if (m_categories[i] == category) {
				m_current_category_index = i;
				return *this;
			}
		}
		m_current_category_index = m_categories.size();
		m_categories.push_back(category);
		m_by_category.push_back({ });

		return *this;
	}

	/// Register a new option with its long name and optional short alias.
	/// Throws DefinitionError if the name is invalid or already registered.
	Option& add_option(const std::string& long_name, const std::string& short_name = "")
	{
		if (long_name.size() < 2 || long_name[0] != '-') {
			throw std::runtime_error("unknown definition string: " + long_name);
		}
		assert(long_name.size() >= 2 && long_name[0] == '-');
		if (m_opts.count(long_name) != 0) {
			throw std::runtime_error("duplicate option: " + long_name);
		}
		if (!short_name.empty() && m_alias.count(short_name) != 0) {
			throw std::runtime_error("duplicate alias: " + short_name);
		}
		m_opts[long_name] = Option { };

		m_by_category[m_current_category_index].insert(long_name);

		m_opts.at(long_name).m_long = long_name;
		if (!short_name.empty()) {
			m_alias[short_name] = long_name;
			m_opts.at(long_name).m_short = short_name;
		}

		m_opt_values[long_name] = { };

		return m_opts.at(long_name);
	}

	/// Register a new required positional argument.
	Positional& add_positional(const std::string& name)
	{
		m_positionals.push_back(Positional { name });
		return m_positionals.back();
	}

	/// Register a catch-all for remaining positional arguments.
	Rest& add_rest(const std::string& name)
	{
		m_rest = Rest { name };
		return *m_rest;
	}

	/// Enable or disable POSIX-style short-option combination (e.g. -abc -> -a -b -c).
	/// When enabled, a single token beginning with one dash and containing multiple
	/// characters is expanded into individual short options, provided they are all
	/// registered as flags. Disabled by default.
	Parser& enable_posix_short_combination(bool enable = true)
	{
		m_posix_short = enable;
		return *this;
	}

	/// Enable or disable --key=value notation for passing option values.
	/// When enabled, a token containing '=' after the option name is split
	/// so the value is taken directly without consuming the next argv slot.
	/// Disabled by default.
	Parser& enable_equals_value(bool enable = true)
	{
		m_equals_value = enable;
		return *this;
	}

	/// Parse command-line arguments into internal storage.
	/// Does not execute callbacks — call do_action() afterward.
	/// Returns true on success, false on failure. Use last_error() for the message.
	bool parse(int argc, const char* argv[])
	{
		try {
			if (argc <= 0) {
				throw std::runtime_error("argc should be positive");
			}

			int idx = 1;
			bool verbatim = false;

			pre_parse_reset();

			while (idx < argc) {
				std::string token = argv[idx];
				if (verbatim || token.empty() || token[0] != '-') {
					process_positional(token);
					idx++;
				} else if (token == "--") {
					verbatim = true;
					idx++;
				} else if (try_expand_posix_short(token)) {
					idx++;
				} else {
					consume_option(token, argc, argv, idx);
					idx++;
				}
			}
			post_parse_validate();
		} catch (std::runtime_error& e) {
			m_last_error = e.what();
			return false;
		}
		return true;
	}

	/// Execute stored callbacks for all parsed options, positionals, and rest arguments.
	/// Must be called after parse().
	/// Returns true on success, false on failure. Use last_error() for the message.
	bool do_action()
	{
		try {
			for (const auto& p : m_opt_values) {
				const auto& key = p.first;
				const auto& vals = p.second;
				assert(m_opts.count(key) > 0);

				for (const auto& val : vals) {
					m_opts[key].m_action(val);
				}
			}
			for (size_t i = 0; i < m_positional_values.size(); i++) {
				m_positionals[i].m_action(m_positional_values[i]);
			}
			if (m_rest) {
				for (size_t i = 0; i < m_rest_values.size(); i++) {
					m_rest->m_action(m_rest_values[i]);
				}
			}
		} catch (std::exception& e) {
			m_last_error = e.what();
			return false;
		}
		return true;
	}

	/// Return the last value associated with an option, or std::nullopt if absent.
	std::optional<std::string> present(const std::string& key) const
	{
		auto it = m_opt_values.find(resolve_alias(key));

		if (it == m_opt_values.end()) {
			return std::nullopt;
		} else {
			std::string val = it->second.back();
			return val;
		}
	}

	/// Return all values associated with an option, or an empty vector if absent.
	std::vector<std::string> present_multi(const std::string& key) const
	{
		auto it = m_opt_values.find(resolve_alias(key));
		if (it == m_opt_values.end()) {
			return { };
		} else {
			std::vector<std::string> val = it->second;
			return val;
		}
	}

	/// Return the total number of values collected for an option.
	size_t count(const std::string& key) const
	{
		auto it = m_opt_values.find(resolve_alias(key));
		if (it == m_opt_values.end()) {
			return 0;
		}
		return it->second.size();
	}

	/// Return the number of positional arguments consumed during parsing.
	size_t count_positional() const
	{
		return m_positional_values.size();
	}

	const std::string& last_error() const
	{
		return m_last_error;
	}
};

} // namespace cli_option_parser

#endif
