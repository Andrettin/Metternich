import QtQuick
import QtQuick.Controls
import ".."

DialogBase {
	id: dialog
	title: "Appoint " + deity_slot_name
	width: 256 * scale_factor
	height: content_height
	
	readonly property int content_height: cancel_button.y + cancel_button.height + 8 * scale_factor
	
	property var deity_slot: null
	readonly property string deity_slot_name: deity_slot ? deity_slot.get_slot_name_qstring(metternich.game.player_domain) : ""
	readonly property var deities: deity_slot ? metternich.game.player_domain.game_data.government.get_available_deities_qvariant_list(deity_slot) : []
	
	SmallText {
		id: text_label
		anchors.top: title_item.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
		text: "Which " + metternich.game.player_domain.game_data.religion.get_deity_name_qstring().toLowerCase() + " shall we appoint as our " + deity_slot_name.toLowerCase() + "?"
		wrapMode: Text.WordWrap
	}
	
	Column {
		id: deity_button_column
		anchors.top: text_label.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: deities.length > 0
		
		Repeater {
			model: deities
			
			TextButton {
				id: deity_button
				text: format_text(deity.get_cultural_name_qstring(metternich.game.player_domain.game_data.culture))
				width: dialog.width - 16 * scale_factor
				tooltip: modifier_string.length > 0 ? format_text(small_text(modifier_string)) : ""
				
				readonly property var deity: model.modelData
				readonly property string modifier_string: deity.get_modifier_qstring(metternich.game.player_domain, false)
				readonly property string tooltip_string: modifier_string
				
				onClicked: {
					if (metternich.game.player_domain.game_data.government.can_appoint_idea_qobject(deity) || deity === metternich.game.player_domain.game_data.government.get_idea_qobject(deity_slot)) {
						metternich.game.player_domain.game_data.government.appoint_idea_qobject(deity)
						dialog.close()
					} else {
						metternich.defines.error_sound.play()
					}
				}
			}
		}
	}
	
	TextButton {
		id: cancel_button
		anchors.top: deity_button_column.visible ? deity_button_column.bottom : text_label.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		text: "Cancel"
		onClicked: {
			dialog.close()
		}
	}
	
	onClosed: {
		deity_slot = null
	}
}
