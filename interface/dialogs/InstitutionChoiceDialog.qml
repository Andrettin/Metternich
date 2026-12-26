import QtQuick
import QtQuick.Controls
import ".."

DialogBase {
	id: dialog
	title: "Appoint " + institution_slot_name
	width: 256 * scale_factor
	height: content_height
	
	readonly property int content_height: cancel_button.y + cancel_button.height + 8 * scale_factor
	
	property var institution_type: null
	readonly property string institution_type_name: institution_type ? institution_type.name : ""
	readonly property string institution_slot_name: institution_type ? institution_type.slot_name : ""
	readonly property var institutions: institution_type ? metternich.game.player_domain.game_data.government.get_available_institutions_qvariant_list(institution_type) : []
	
	SmallText {
		id: text_label
		anchors.top: title_item.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
		text: "Which " + (institution_type_name === institution_slot_name ? "institution" : institution_type_name.toLowerCase()) + " shall we appoint as our " + institution_slot_name.toLowerCase() + "?"
		wrapMode: Text.WordWrap
	}
	
	Column {
		id: institution_button_column
		anchors.top: text_label.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: institutions.length > 0
		
		Repeater {
			model: institutions
			
			TextButton {
				id: institution_button
				text: format_text(institution.name)
				width: dialog.width - 16 * scale_factor
				tooltip: modifier_string.length > 0 ? format_text(small_text(modifier_string)) : ""
				
				readonly property var institution: model.modelData
				readonly property string modifier_string: institution.get_modifier_qstring(metternich.game.player_domain, false)
				readonly property string tooltip_string: modifier_string
				
				onClicked: {
					if (metternich.game.player_domain.game_data.government.can_appoint_idea_qobject(institution) || institution === metternich.game.player_domain.game_data.government.get_idea_qobject(institution_type)) {
						metternich.game.player_domain.game_data.government.appoint_idea_qobject(institution)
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
		anchors.top: institution_button_column.visible ? institution_button_column.bottom : text_label.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		text: "Cancel"
		onClicked: {
			dialog.close()
		}
	}
	
	onClosed: {
		institution_type = null
	}
}
