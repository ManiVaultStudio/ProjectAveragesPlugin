#include "ProjectAveragesPlugin.h"
#include <ManiVaultStudio/StreamedPointData.h>

#include <event/Event.h>
#include <util/Serialization.h>
#include <PointData/DimensionsPickerAction.h>

#include <QtCore>
#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>

#include <cstdint>

Q_PLUGIN_METADATA(IID "studio.manivault.ProjectAveragesPlugin")
using namespace mv;
using namespace mv::plugin;

namespace
{
template<typename Task>
class TaskCompletionGuard
{
public:
    explicit TaskCompletionGuard(Task& task) : _task(task) {}
    ~TaskCompletionGuard()
    {
        if (_active) {
            _task.setProgress(1.0f);
            _task.setFinished();
        }
    }

    void finish()
    {
        _task.setProgress(1.0f);
        _task.setFinished();
        _active = false;
    }

private:
    Task& _task;
    bool _active = true;
};
}



ProjectAveragesPlugin::ProjectAveragesPlugin(const PluginFactory* factory) :
    AnalysisPlugin(factory),
    _settingsAction(this)
{
}

ProjectAveragesPlugin::~ProjectAveragesPlugin()
{
    // The dataset can outlive its analysis when the plugin manager resets first.
    for (auto& output : getOutputDatasets()) {
        if (output.isValid() && output->getAnalysis() == this)
            output->setAnalysis(nullptr);
    }
}

void ProjectAveragesPlugin::init()
{
    // get the input dataset
    _positionDataset = getInputDataset<Points>(); // this should be plotted as a 2D scatter plot

    // initialize an output dataset
    if (!outputDataInit())
    {
        setOutputDataset(Dataset<Points>(mv::data().createDerivedDataset("Mapped dataset", getInputDataset(), getInputDataset())));
    }



    const auto triggerUpdate = [this]() {triggerMapping(); };
    connect(&_settingsAction.getUpdateTriggerAction(), &TriggerAction::triggered, this, triggerUpdate);


    const auto updateAverageDatasetPickerAction = [this]() {

        if (_settingsAction.getAverageDatasetPickerAction().getCurrentDataset().isValid())
        {
			_settingsAction.getAveragesPointDatasetDimensionsPickerAction().setPointsDataset(_settingsAction.getAverageDatasetPickerAction().getCurrentDataset());
        }
        bool validity = checkValidity();


        if (validity)
        {
            if (_settingsAction.getAutoUpdateAction().isChecked())
            {
                triggerMapping();
            }

        }

        };
    connect(&_settingsAction.getAverageDatasetPickerAction(), &DatasetPickerAction::currentIndexChanged, this, updateAverageDatasetPickerAction);

    const auto updateAveragesClusterDatasetPickerAction = [this]() {
        bool validity = checkValidity();
        if (validity)
        {
            if (_settingsAction.getAutoUpdateAction().isChecked())
            {
                triggerMapping();
            }

        }
        };
    connect(&_settingsAction.getAveragesClusterDatasetPickerAction(), &DatasetPickerAction::currentIndexChanged, this, updateAveragesClusterDatasetPickerAction);

    const auto updatePositionClusterDatasetPickerAction = [this]() {
        bool validity = checkValidity();
        if (validity)
        {
            if (_settingsAction.getAutoUpdateAction().isChecked())
            {
                triggerMapping();
            }

        }
        };
    connect(&_settingsAction.getPositionClusterDatasetPickerAction(), &DatasetPickerAction::currentIndexChanged, this, updatePositionClusterDatasetPickerAction);

    const auto updateAveragesPointDatasetDimensionsPickerAction = [this]() {
        bool validity = checkValidity();
        if (validity)
        {
            if (_settingsAction.getAutoUpdateAction().isChecked())
            {
                triggerMapping();
            }

        }
        };
    connect(&_settingsAction.getAveragesPointDatasetDimensionsPickerAction(), &DimensionPickerAction::currentDimensionIndexChanged, this, updateAveragesPointDatasetDimensionsPickerAction);

    connect(&_settingsAction.getExportToCSVAction(), &TriggerAction::triggered, this, [this]() {
        exportMappedScalarsToCSV();
    });


    bool validity=checkValidity();

    getOutputDataset()->addAction(_settingsAction);

}

bool ProjectAveragesPlugin::checkValidity()
{
    if (!_positionDataset.isValid() || !_settingsAction.getAverageDatasetPickerAction().getCurrentDataset().isValid() || !_settingsAction.getAveragesClusterDatasetPickerAction().getCurrentDataset().isValid() || !_settingsAction.getPositionClusterDatasetPickerAction().getCurrentDataset().isValid() || _settingsAction.getAveragesPointDatasetDimensionsPickerAction().getCurrentDimensionIndex() < 0)
    {
        _settingsAction.getUpdateTriggerAction().setDisabled(true);
		return false;
    }
    else
    {
        _settingsAction.getUpdateTriggerAction().setEnabled(true);
		return true;
	}
}

void ProjectAveragesPlugin::triggerMapping()
{
    if (!_positionDataset.isValid() || !_settingsAction.getAverageDatasetPickerAction().getCurrentDataset().isValid() || !_settingsAction.getAveragesClusterDatasetPickerAction().getCurrentDataset().isValid() || !_settingsAction.getPositionClusterDatasetPickerAction().getCurrentDataset().isValid() || _settingsAction.getAveragesPointDatasetDimensionsPickerAction().getCurrentDimensionIndex()<0)
    {
        qDebug() << "Position dataset or average dataset is not set or invalid";
		return;
    }
    else
    {
        mapAveragesToScalars();
    }
}

void ProjectAveragesPlugin::mapAveragesToScalars()
{

    Dataset<Points> averageDataset = _settingsAction.getAverageDatasetPickerAction().getCurrentDataset();
    if (!averageDataset.isValid())
    {
        qDebug() << "Average dataset is not set or invalid";
        return;
    }
    Dataset<Clusters> labelDatasetForAverages = _settingsAction.getAveragesClusterDatasetPickerAction().getCurrentDataset();
    if (!labelDatasetForAverages.isValid())
    {
        qDebug() << "Label dataset for averages is not set or invalid";
        return;
    }

    Dataset<Clusters> labelDataset = _settingsAction.getPositionClusterDatasetPickerAction().getCurrentDataset();
    if (!labelDataset.isValid())
    {
        qDebug() << "Label dataset for positions is not set or invalid";
        return;
    }
    int averageDatasetSelectedDimension = _settingsAction.getAveragesPointDatasetDimensionsPickerAction().getCurrentDimensionIndex();
    if (averageDatasetSelectedDimension < 0 || averageDatasetSelectedDimension >= averageDataset->getNumDimensions())
    {
        qDebug() << "Selected dimension index is out of bounds for the average dataset";
        return;
    }


    auto& datasetTask = getOutputDataset()->getTask();


    datasetTask.setName("Mapping averages");


    datasetTask.setRunning();
    datasetTask.setProgress(0.0f);
    datasetTask.setProgressDescription("Indexing average clusters");
    TaskCompletionGuard taskCompletion(datasetTask);

    // store the labels of average dataset in  a vector
    _labelsInAverages.assign(averageDataset->getNumPoints(), QString{});


    const QVector<Cluster>& labelClustersInAverages = labelDatasetForAverages->getClusters();
    for (int i = 0; i < labelClustersInAverages.size(); ++i)
    {
        const auto& cluster = labelClustersInAverages[i];
        const auto& ptIndices = cluster.getIndices();
        for (const std::uint32_t ptIndex : ptIndices)
        {
            if (ptIndex < _labelsInAverages.size()) {
                _labelsInAverages[ptIndex] = cluster.getName();
            }
            else {

                qCritical() << "ptIndex out of bounds:" << ptIndex << "for cluster" << cluster.getName() << "Check cluster data set and try again";
                datasetTask.setProgressDescription("Invalid point index in average cluster data");
                datasetTask.setProgress(1.0f);
                taskCompletion.finish();
                return;
            }
        }
    }
    _mappedScalars.assign(_positionDataset->getNumPoints(), 0.0f);

    std::vector<float> averagesForSelectedDimension;
    datasetTask.setProgress(0.1f);
    datasetTask.setProgressDescription("Streaming average values");
    try {
        mv::streamed_point_data::copyColumn(averageDataset, averagesForSelectedDimension, averageDatasetSelectedDimension, [&datasetTask](const float fraction) {
            datasetTask.setProgress(0.1f + 0.45f * fraction);
        });
    } catch (const std::exception& exception) {
        qCritical() << "Failed to stream average point data:" << exception.what();
        datasetTask.setProgressDescription("Failed to read the selected average dimension");
        datasetTask.setProgress(1.0f);
        taskCompletion.finish();
        return;
    }

    const QVector<Cluster>& labelClusters = labelDataset->getClusters();
    QHash<QString, const std::vector<std::uint32_t>*> targetIndicesByCluster;
    targetIndicesByCluster.reserve(labelClusters.size());
    for (const auto& cluster : labelClusters) {
        if (!targetIndicesByCluster.contains(cluster.getName()))
            targetIndicesByCluster.insert(cluster.getName(), &cluster.getIndices());
    }

    datasetTask.setProgressDescription("Mapping averages to selected points");
    for (std::size_t i = 0; i < averagesForSelectedDimension.size(); ++i) {
        if (_labelsInAverages[i].isNull())
            continue;
        const auto targetIndices = targetIndicesByCluster.constFind(_labelsInAverages[i]);
        if (targetIndices != targetIndicesByCluster.cend()) {
            for (const std::uint32_t pointIndex : *targetIndices.value()) {
                if (pointIndex >= static_cast<std::size_t>(_mappedScalars.size())) {
                    qCritical() << "Point index" << pointIndex << "in position cluster data is out of bounds";
                    datasetTask.setProgressDescription("Invalid point index in position cluster data");
                    taskCompletion.finish();
                    return;
                }
                _mappedScalars[pointIndex] = averagesForSelectedDimension[i];
            }
        }
        if ((i + 1) % std::max<std::size_t>(1, averagesForSelectedDimension.size() / 100) == 0 || i + 1 == averagesForSelectedDimension.size())
            datasetTask.setProgress(0.55f + 0.4f * static_cast<float>(i + 1) / static_cast<float>(std::max<std::size_t>(1, averagesForSelectedDimension.size())));
    }
    QString geneName = _settingsAction.getAveragesPointDatasetDimensionsPickerAction().getCurrentDimensionName();
    if (geneName.isEmpty())
    {
        geneName = "Dim" + QString::number(averageDatasetSelectedDimension);
    }

    // Update the output dataset with the mapped scalars
    getOutputDataset<Points>()->setData<float>(_mappedScalars.data(), _mappedScalars.size(), 1);
    events().notifyDatasetDataChanged(getOutputDataset<Points>());

    getOutputDataset<Points>()->setDimensionNames({ geneName });
	events().notifyDatasetDataDimensionsChanged(getOutputDataset<Points>());
    datasetTask.setProgressDescription("Finalizing");
    taskCompletion.finish();
}

void ProjectAveragesPlugin::onDataEvent(mv::DatasetEvent* dataEvent)
{
    // The data event has a type so that we know what type of data event occurred (e.g. data added, changed, removed, renamed, selection changes)
    switch (dataEvent->getType()) {

        // A points dataset was added
        case EventType::DatasetAdded:
        {
            // Cast the data event to a data added event
            const auto dataAddedEvent = static_cast<DatasetAddedEvent*>(dataEvent);

            // Get the GUI name of the added points dataset and print to the console
            qDebug() << dataAddedEvent->getDataset()->getGuiName() << "was added";

            break;
        }

        // Points dataset data has changed
        case EventType::DatasetDataChanged:
        {
            // Cast the data event to a data changed event
            const auto dataChangedEvent = static_cast<DatasetDataChangedEvent*>(dataEvent);

            // Get the GUI name of the points dataset of which the data changed and print to the console
            qDebug() << dataChangedEvent->getDataset()->getGuiName() << "data changed";

            break;
        }

        // Points dataset data was removed
        case EventType::DatasetRemoved:
        {
            // Cast the data event to a data removed event
            const auto dataRemovedEvent = static_cast<DatasetRemovedEvent*>(dataEvent);

            // Get the GUI name of the removed points dataset and print to the console
            qDebug() << dataRemovedEvent->getDataset()->getGuiName() << "was removed";

            break;
        }

        // Points dataset selection has changed
        case EventType::DatasetDataSelectionChanged:
        {
            // Cast the data event to a data selection changed event
            const auto dataSelectionChangedEvent = static_cast<DatasetDataSelectionChangedEvent*>(dataEvent);

            // Get points dataset
            const auto& changedDataSet = dataSelectionChangedEvent->getDataset();

            // Get the selection set that changed
            const auto selectionSet = changedDataSet->getSelection<Points>();

            // Print to the console
            qDebug() << changedDataSet->getGuiName() << "selection has changed";

            break;
        }

        default:
            break;
    }
}

void ProjectAveragesPlugin::exportMappedScalarsToCSV()
{

    if (_mappedScalars.size() == 0)
    {
        QMessageBox::warning(nullptr, "Warning", "No values imputed, impute a feature first.");
        return;
    }

    QString geneName = _settingsAction.getAveragesPointDatasetDimensionsPickerAction().getCurrentDimensionName();

    // get cell labels
    QVariantList parentSampleNameList;
    if (_positionDataset.isValid() && _positionDataset->hasProperty("Sample Names"))
    {
        parentSampleNameList = _positionDataset->getProperty("Sample Names").toList();
    }

    QString safeFileName = geneName;
    safeFileName.replace(":", "_"); // Avoid :, changes "chr4:135..." to "chr4_135..."

    QString defaultPathAndName = safeFileName + ".csv";

    // save dialog
    QString fullPath = QFileDialog::getSaveFileName(
        nullptr,
        QObject::tr("Save Mapped Scalars as CSV"),
        defaultPathAndName,
        QObject::tr("CSV Files (*.csv);;All Files (*)") // Filter so it saves as .csv
    );

    if (fullPath.isEmpty()) {
        qDebug() << "Saving canceled." << geneName;
        return;
    }

    QFile file(fullPath);

    // Check if the file successfully opens
    if (file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream out(&file);

        // Write CSV headers
        out << "cell_label," << geneName << "\n";

        for (int i = 0; i < _mappedScalars.size(); ++i)
        {
            QString cellLabel = "Unknown"; // in case no cellLabel

            // Safety check
            if (i < parentSampleNameList.size()) {
                cellLabel = parentSampleNameList[i].toString();
            }

            out << cellLabel << "," << _mappedScalars[i] << "\n";
        }

        file.close();

        qDebug() << "Successfully saved to:" << fullPath;
    }
    else
    {
        qDebug() << "Failed to open file for writing:" << fullPath;
    }

}

// =============================================================================
// Serialization
// =============================================================================

void ProjectAveragesPlugin::fromVariantMap(const QVariantMap& variantMap)
{
    AnalysisPlugin::fromVariantMap(variantMap);
    mv::util::variantMapMustContain(variantMap, "ProjectAveragesPlugin:Settings");
    _settingsAction.fromVariantMap(variantMap["ProjectAveragesPlugin:Settings"].toMap());
}

QVariantMap ProjectAveragesPlugin::toVariantMap() const
{
    QVariantMap variantMap = AnalysisPlugin::toVariantMap();

    _settingsAction.insertIntoVariantMap(variantMap);

    return variantMap;
}


// =============================================================================
// Plugin Factory
// =============================================================================

ProjectAveragesPluginFactory::ProjectAveragesPluginFactory()
{
    setIconByName("chart-line");
}

AnalysisPlugin* ProjectAveragesPluginFactory::produce()
{
    return new ProjectAveragesPlugin(this);
}

mv::DataTypes ProjectAveragesPluginFactory::supportedDataTypes() const
{
    DataTypes supportedTypes;

    // This analysis plugin is compatible with points datasets
    supportedTypes.append(PointType);

    return supportedTypes;
}

mv::gui::PluginTriggerActions ProjectAveragesPluginFactory::getPluginTriggerActions(const mv::Datasets& datasets) const
{
    PluginTriggerActions pluginTriggerActions;

    const auto getPluginInstance = [this](const Dataset<Points>& dataset) -> ProjectAveragesPlugin* {
        return dynamic_cast<ProjectAveragesPlugin*>(plugins().requestPlugin(getKind(), { dataset }));
    };

    const auto numberOfDatasets = datasets.count();

    if (numberOfDatasets >= 1 && PluginFactory::areAllDatasetsOfTheSameType(datasets, PointType)) {
        auto pluginTriggerAction = new PluginTriggerAction(const_cast<ProjectAveragesPluginFactory*>(this), this, "Project Averages", "Project cluster averages to a 2D map", icon(), [this, getPluginInstance, datasets](PluginTriggerAction& pluginTriggerAction) -> void {
            for (auto dataset : datasets)
                getPluginInstance(dataset);
            });

        pluginTriggerActions << pluginTriggerAction;
    }

    return pluginTriggerActions;
}
