#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

Q_MOC_INCLUDE("character/character.h")
Q_MOC_INCLUDE("ui/portrait.h")

namespace metternich {

class character;
class domain;
class domain_event;
class portrait;
enum class work_of_art_type;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class effect_list;

template <typename scope_type>
class mean_time_to_happen;

class work_of_art final : public named_data_entry, public data_type<work_of_art>
{
	Q_OBJECT

	Q_PROPERTY(metternich::work_of_art_type type MEMBER type READ get_type NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* portrait MEMBER portrait READ get_portrait NOTIFY changed)
	Q_PROPERTY(QDate date MEMBER date READ get_date NOTIFY changed)
	Q_PROPERTY(const metternich::character* creator MEMBER creator READ get_creator NOTIFY changed)
	Q_PROPERTY(QString description READ get_description_qstring NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "work_of_art";
	static constexpr const char property_class_identifier[] = "metternich::work_of_art*";
	static constexpr const char database_folder[] = "works_of_art";

public:
	explicit work_of_art(const std::string &identifier);
	~work_of_art();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	work_of_art_type get_type() const
	{
		return this->type;
	}

	const metternich::portrait *get_portrait() const
	{
		return this->portrait;
	}

	const QDate &get_date() const
	{
		return this->date;
	}

	const character *get_creator() const
	{
		return this->creator;
	}

	const std::string &get_description() const
	{
		return this->description;
	}

	Q_INVOKABLE void set_description(const std::string &description)
	{
		this->description = description;
	}

	QString get_description_qstring() const
	{
		return QString::fromStdString(this->get_description());
	}

	const domain_event *get_event() const
	{
		return this->event;
	}

signals:
	void changed();

private:
	work_of_art_type type{};
	const metternich::portrait *portrait = nullptr;
	QDate date; //the historical year that this work of art was created or published
	const character *creator = nullptr;
	std::string description;
	std::unique_ptr<and_condition<domain>> conditions;
	std::unique_ptr<effect_list<const domain>> effects;
	std::unique_ptr<mean_time_to_happen<domain>> mean_time_to_happen;
	const domain_event *event = nullptr;
};

}
