#pragma once

namespace archimedes {
	class gsml_data;
	class gsml_property;

	template <int N>
	class fractional_int;

	using decimillesimal_int = fractional_int<4>;
}

namespace metternich {

class character;
class domain;
class military_unit;
class province;
class site;

template <typename scope_type>
class modifier_effect;

//a modifier (i.e. a collection of modifier effects)
template <typename scope_type>
class modifier final
{
public:
	static std::string get_merged_effects_string(const std::vector<std::pair<const modifier_effect<scope_type> *, decimillesimal_int>> &merged_effects, const scope_type *scope, const size_t indent = 0, const bool ignore_decimals = true, const std::string_view separator = "\n");

	modifier();
	virtual ~modifier();

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);
	void process_gsml_data(const gsml_data &data);

	[[nodiscard]] QCoro::Task<void> apply(scope_type *scope, const decimillesimal_int &multiplier) const;
	[[nodiscard]] QCoro::Task<void> apply(scope_type *scope, const int multiplier = 1) const;
	[[nodiscard]] QCoro::Task<void> remove(scope_type *scope, const int multiplier = 1) const;
	std::string get_string(const scope_type *scope, const decimillesimal_int &multiplier, const size_t indent = 0, const bool ignore_decimals = true, const std::string &separator = "\n") const;
	std::string get_string(const scope_type *scope, const int multiplier = 1, const size_t indent = 0, const std::string &separator = "\n") const;
	std::string get_single_line_string(const scope_type *scope, const int multiplier = 1) const;

	const std::vector<std::unique_ptr<modifier_effect<scope_type>>> &get_modifier_effects() const
	{
		return this->modifier_effects;
	}

	void add_modifier_effect(std::unique_ptr<modifier_effect<scope_type>> &&modifier_effect);
	bool has_positive_modifier_effect() const;

	void merge_effects(std::vector<std::pair<const modifier_effect<scope_type> *, decimillesimal_int>> &merged_effects, const scope_type *scope) const;

private:
	std::vector<std::unique_ptr<modifier_effect<scope_type>>> modifier_effects;
};

extern template class modifier<const character>;
extern template class modifier<const domain>;
extern template class modifier<military_unit>;
extern template class modifier<const province>;
extern template class modifier<const site>;

}
