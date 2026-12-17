#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "economy/commodity_container.h"
#include "map/terrain_type_container.h"

Q_MOC_INCLUDE("character/skill.h")
Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace archimedes {
	enum class direction;
}

namespace metternich {

class civilian_unit_type;
class domain;
class icon;
class province;
class skill;
class technology;
class tile;

template <typename scope_type>
class modifier;

class pathway final : public named_data_entry, public data_type<pathway>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(std::filesystem::path image_filepath MEMBER image_filepath WRITE set_image_filepath)
	Q_PROPERTY(int transport_level MEMBER transport_level READ get_transport_level NOTIFY changed)
	Q_PROPERTY(const metternich::skill* construction_skill MEMBER construction_skill READ get_construction_skill NOTIFY changed)
	Q_PROPERTY(metternich::pathway* required_pathway MEMBER required_pathway NOTIFY changed)
	Q_PROPERTY(metternich::technology* required_technology MEMBER required_technology NOTIFY changed)
	Q_PROPERTY(metternich::technology* river_crossing_required_technology MEMBER river_crossing_required_technology NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "pathway";
	static constexpr const char property_class_identifier[] = "metternich::pathway*";
	static constexpr const char database_folder[] = "pathways";

	explicit pathway(const std::string &identifier);
	~pathway();

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const metternich::icon *get_icon() const
	{
		return this->icon;
	}

	const std::filesystem::path &get_image_filepath() const
	{
		return this->image_filepath;
	}

	void set_image_filepath(const std::filesystem::path &filepath);

	int get_transport_level() const
	{
		return this->transport_level;
	}

	const std::vector<const civilian_unit_type *> &get_builder_civilian_unit_types() const
	{
		return this->builder_civilian_unit_types;
	}

	void add_builder_civilian_unit_type(const civilian_unit_type *civilian_unit_type)
	{
		this->builder_civilian_unit_types.push_back(civilian_unit_type);
	}

	const skill *get_construction_skill() const
	{
		return this->construction_skill;
	}

	const pathway *get_required_pathway() const
	{
		return this->required_pathway;
	}

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	const technology *get_river_crossing_required_technology() const
	{
		return this->river_crossing_required_technology;
	}

	const technology *get_terrain_required_technology(const terrain_type *terrain) const;

	const commodity_map<decimillesimal_int> &get_commodity_costs() const
	{
		return this->commodity_costs;
	}

	commodity_map<decimillesimal_int> get_commodity_costs_for_province(const province *province) const;
	std::string get_commodity_costs_string_for_province(const metternich::province *province, const bool single_line) const;
	Q_INVOKABLE QString get_commodity_costs_qstring_for_province(const metternich::province *province, const bool single_line) const;

	const metternich::modifier<const province> *get_modifier() const
	{
		return this->modifier.get();
	}

	const metternich::modifier<const domain> *get_domain_modifier() const
	{
		return this->domain_modifier.get();
	}

	bool is_buildable_in_province(const province *province) const;

	std::string get_modifier_string(const metternich::province *province, const bool single_line) const;
	Q_INVOKABLE QString get_modifier_qstring(const metternich::province *province, const bool single_line) const;

signals:
	void changed();

private:
	const metternich::icon *icon = nullptr;
	std::filesystem::path image_filepath;
	int transport_level = 0;
	std::vector<const civilian_unit_type *> builder_civilian_unit_types;
	const skill *construction_skill = nullptr;
	pathway *required_pathway = nullptr;
	technology *required_technology = nullptr;
	technology *river_crossing_required_technology = nullptr;
	terrain_type_map<const technology *> terrain_required_technologies;
	commodity_map<decimillesimal_int> commodity_costs;
	decimillesimal_int wealth_cost;
	commodity_map<int> commodity_cost_weights;
	std::unique_ptr<const metternich::modifier<const province>> modifier;
	std::unique_ptr<const metternich::modifier<const domain>> domain_modifier;
};

}
