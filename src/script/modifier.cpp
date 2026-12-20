#include "metternich.h"

#include "script/modifier.h"

#include "database/gsml_property.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
std::string modifier<scope_type>::get_merged_effects_string(const std::vector<std::pair<const modifier_effect<scope_type> *, decimillesimal_int>> &merged_effects, const scope_type *scope, const size_t indent, const bool ignore_decimals, const std::string_view separator)
{
	std::string str;
	for (const auto &[modifier_effect, merged_value] : merged_effects) {
		if (modifier_effect->is_hidden(scope)) {
			continue;
		}

		if (modifier_effect->is_mergeable() && merged_value == 0) {
			continue;
		}

		if (!str.empty()) {
			str += separator;
		}

		if (modifier_effect->is_mergeable()) {
			str += modifier_effect->get_value_string(scope, merged_value, indent, ignore_decimals, std::string(separator));
		} else {
			str += modifier_effect->get_string(scope, decimillesimal_int(1), indent, ignore_decimals, std::string(separator));
		}
	}
	return str;
}

template <typename scope_type>
modifier<scope_type>::modifier()
{
}

template <typename scope_type>
modifier<scope_type>::~modifier()
{
}

template <typename scope_type>
void modifier<scope_type>::process_gsml_property(const gsml_property &property)
{
	std::unique_ptr<modifier_effect<scope_type>> effect = modifier_effect<scope_type>::from_gsml_property(property);
	this->add_modifier_effect(std::move(effect));
}

template <typename scope_type>
void modifier<scope_type>::process_gsml_scope(const gsml_data &scope)
{
	std::unique_ptr<modifier_effect<scope_type>> effect = modifier_effect<scope_type>::from_gsml_scope(scope);
	this->add_modifier_effect(std::move(effect));
}

template <typename scope_type>
void modifier<scope_type>::process_gsml_data(const gsml_data &data)
{
	data.process(this);
}

template <typename scope_type>
QCoro::Task<void> modifier<scope_type>::apply(scope_type *scope, const decimillesimal_int &multiplier) const
{
	for (const std::unique_ptr<modifier_effect<scope_type>> &modifier_effect : this->modifier_effects) {
		co_await modifier_effect->apply_coro(scope, multiplier);
	}
}

template <typename scope_type>
QCoro::Task<void> modifier<scope_type>::apply(scope_type *scope, const int multiplier) const
{
	co_await this->apply(scope, decimillesimal_int(multiplier));
}

template <typename scope_type>
QCoro::Task<void> modifier<scope_type>::remove(scope_type *scope, const int multiplier) const
{
	co_await this->apply(scope, decimillesimal_int(-multiplier));
}

template <typename scope_type>
std::string modifier<scope_type>::get_string(const scope_type *scope, const decimillesimal_int &multiplier, const size_t indent, const bool ignore_decimals, const std::string &separator) const
{
	std::string str;
	for (const std::unique_ptr<modifier_effect<scope_type>> &modifier_effect : this->modifier_effects) {
		if (modifier_effect->is_hidden(scope)) {
			continue;
		}

		if (!str.empty()) {
			str += separator;
		}

		if (indent > 0) {
			str += std::string(indent, '\t');
		}

		str += modifier_effect->get_string(scope, multiplier, indent, ignore_decimals, separator);
	}
	return str;
}

template <typename scope_type>
std::string modifier<scope_type>::get_string(const scope_type *scope, const int multiplier, const size_t indent, const std::string &separator) const
{
	return this->get_string(scope, decimillesimal_int(multiplier), indent, true, separator);
}

template <typename scope_type>
std::string modifier<scope_type>::get_single_line_string(const scope_type *scope, const int multiplier) const
{
	return this->get_string(scope, multiplier, 0, ", ");
}

template <typename scope_type>
void modifier<scope_type>::add_modifier_effect(std::unique_ptr<modifier_effect<scope_type>> &&modifier_effect)
{
	this->modifier_effects.push_back(std::move(modifier_effect));
}

template <typename scope_type>
bool modifier<scope_type>::has_positive_modifier_effect() const
{
	return std::ranges::any_of(this->get_modifier_effects(), [](const auto &modifier_effect) {
		return !modifier_effect->is_negative(modifier_effect->get_value());
	});
}

template <typename scope_type>
void modifier<scope_type>::merge_effects(std::vector<std::pair<const modifier_effect<scope_type> *, decimillesimal_int>> &merged_effects, const scope_type *scope) const
{
	for (const auto &modifier_effect : this->get_modifier_effects()) {
		bool found_existing = false;
		if (modifier_effect->is_mergeable()) {
			for (auto &[merged_effect, merged_effect_value] : merged_effects) {
				if (merged_effect->get_identifier() == modifier_effect->get_identifier() && merged_effect->get_base_string(scope) == modifier_effect->get_base_string(scope)) {
					found_existing = true;
					merged_effect_value += modifier_effect->get_value();
					break;
				}
			}
		}
		if (!found_existing) {
			merged_effects.emplace_back(modifier_effect.get(), modifier_effect->get_value());
		}
	}
}

template class modifier<const character>;
template class modifier<const domain>;
template class modifier<military_unit>;
template class modifier<const province>;
template class modifier<const site>;

}
